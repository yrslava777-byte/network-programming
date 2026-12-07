#include "net.hpp"

std::vector<Socket> clients;
std::vector<Socket> connections;
std::mutex guard;

void serve(Socket fd) {
    std::string buffer, name;
    bool active = true;
    char data[1024];
    while (active && !stopping) {
        auto n = recv(fd, data, sizeof(data), 0);
        if (n < 0 && interrupted()) continue;
        if (n <= 0) break;
        active = lines(buffer, data, n, [&](const std::string& line) {
            if (!active) return;
            std::lock_guard<std::mutex> lock(guard);
            if (name.empty()) {
                if (!valid_name(line)) { active = false; return; }
                name = line;
                clients.push_back(fd);
                std::cout << "Connected: " << name << '\n';
            } else if (!line.empty()) {
                std::string message = name + ": " + line + "\n";
                std::cout << message;
                for (Socket other : clients)
                    if (other != fd && !send_all(other, message))
                        shutdown(other, shutdown_both);
            }
        }) && active;
    }
    std::lock_guard<std::mutex> lock(guard);
    clients.erase(std::remove(clients.begin(), clients.end(), fd), clients.end());
    shutdown(fd, shutdown_both);
    connections.erase(std::remove(connections.begin(), connections.end(), fd), connections.end());
    close_socket(fd);
    std::cout << "Disconnected: " << name << '\n';
}

int main(int argc, char** argv) {
    try {
        setup();
        int port = port_from(argc, argv, 54000);
        Socket listener = socket_for(port, true);
        std::vector<std::thread> workers;

        std::cout << "Thread server: 127.0.0.1:" << port << '\n';
        while (!stopping) {
            PollFd ready{listener, POLLIN, 0};
            if (wait_sockets(&ready, 1, 200) <= 0) continue;
            Socket fd = accept(listener, nullptr, nullptr);
            if (fd != invalid_socket) {
                { std::lock_guard<std::mutex> lock(guard); connections.push_back(fd); }
                workers.emplace_back(serve, fd);
            }
        }
        close_socket(listener);
        {
            std::lock_guard<std::mutex> lock(guard);
            for (Socket fd : connections) shutdown(fd, shutdown_both);
        }
        for (auto& worker : workers) worker.join();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
