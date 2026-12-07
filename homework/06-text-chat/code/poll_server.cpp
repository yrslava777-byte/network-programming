#include "net.hpp"

struct Client {
    Socket fd;
    std::string name, input, output;
};

int main(int argc, char** argv) {
    try {
        setup();
        int port = port_from(argc, argv, 54001);
        Socket listener = socket_for(port, true);
        nonblocking(listener);
        std::vector<Client> clients;
        std::cout << "Poll server: 127.0.0.1:" << port << '\n';
        while (!stopping) {
            std::vector<PollFd> ready{{listener, POLLIN, 0}};
            for (const auto& client : clients)
                ready.push_back({client.fd, static_cast<short>(
                    POLLIN | (client.output.empty() ? 0 : POLLOUT)), 0});
            if (wait_sockets(ready.data(), ready.size(), 200) <= 0) continue;
            for (std::size_t i = 0; i < clients.size(); ++i) {
                auto& client = clients[i];
                short events = ready[i + 1].revents;
                bool alive = !(events & (POLLERR | POLLNVAL));
                if (events & (POLLIN | POLLHUP)) {
                    char data[1024];
                    auto n = recv(client.fd, data, sizeof(data), 0);
                    if (n > 0) {
                        alive = lines(client.input, data, n,
                            [&](const std::string& line) {
                                if (!alive) return;
                                if (client.name.empty()) {
                                    if (!valid_name(line)) { alive = false; return; }
                                    client.name = line;
                                    std::cout << "Connected: " << line << '\n';
                                } else if (!line.empty()) {
                                    std::string message = client.name + ": " + line + "\n";
                                    std::cout << message;
                                    for (auto& other : clients)
                                        if (other.fd != client.fd && !other.name.empty())
                                            other.output += message;
                                }
                            }) && alive;
                    } else if (n == 0 || (!retry_later())) {
                        alive = false;
                    }
                }
                if (alive && events & POLLOUT && !client.output.empty()) {
                    auto n = socket_send(client.fd, client.output.data(), client.output.size());
                    if (n > 0) client.output.erase(0, n);
                    else if (n == 0 || (!retry_later())) alive = false;
                }
                if (client.output.size() > 1024 * 1024) alive = false;
                if (!alive) {
                    std::cout << "Disconnected: " << client.name << '\n';
                    close_socket(client.fd);
                    client.fd = invalid_socket;
                }
            }
            auto old_size = clients.size();
            clients.erase(std::remove_if(clients.begin(), clients.end(),
                [](const Client& c) { return c.fd == invalid_socket; }), clients.end());
            if (clients.size() != old_size)
                std::cout << "Descriptors removed: " << old_size - clients.size()
                          << "; active: " << clients.size() << '\n';
            if (ready[0].revents & POLLIN) {
                Socket fd;
                while ((fd = accept(listener, nullptr, nullptr)) != invalid_socket) {
                    nonblocking(fd);
                    clients.push_back({fd, {}, {}, {}});
                }
            }
        }
        for (auto& client : clients) close_socket(client.fd);
        close_socket(listener);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
