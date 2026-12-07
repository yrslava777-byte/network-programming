#include "net.hpp"

int main(int argc, char** argv) {
    try {
        setup();
        int port = port_from(argc, argv, 54000);
        std::string name;
        std::cout << "Name:\n";
        name = read_name();
        if (!valid_name(name)) return 1;
        Socket fd = socket_for(port, false);
        if (!send_all(fd, name + "\n")) { close_socket(fd); return 1; }
        std::atomic<bool> active{true};
        std::thread receiver([&] {
            std::string buffer;
            char data[1024];
            while (active && !stopping) {
                auto n = recv(fd, data, sizeof(data), 0);
                if (n < 0 && interrupted()) continue;
                if (n <= 0 || !lines(buffer, data, n, [](const std::string& line) {
                    std::cout << line << '\n';
                })) break;
            }
            active = false;
        });
        std::cout << "Connected. Enter messages; /quit exits.\n";
        std::string keyboard;
        while (active && !stopping) {
            char data[16384];
            int n = read_input(data, sizeof(data));
            if (n < 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                continue;
            }
            if (n == 0) break;
            bool valid = lines(keyboard, data, n, [&](const std::string& message) {
                if (!active) return;
                if (message == "/quit") active = false;
                else if (!send_all(fd, message + "\n")) active = false;
            });
            if (!valid) { std::cout << "Message too long\n"; break; }
        }
        active = false;
        shutdown(fd, shutdown_both);
        receiver.join();
        close_socket(fd);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
