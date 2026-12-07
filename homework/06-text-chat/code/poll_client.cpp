#include "net.hpp"

int main(int argc, char** argv) {
    try {
        setup();
        int port = port_from(argc, argv, 54001);
        std::string name;
        std::cout << "Name:\n";
        name = read_name();
        if (!valid_name(name)) return 1;
        Socket fd = socket_for(port, false);
        nonblocking(fd);
        std::string input, keyboard, output = name + "\n";
        bool active = true, quitting = false;
        std::cout << "Connected. Enter messages; /quit exits.\n";
        while (active && !stopping && (!quitting || !output.empty())) {
            PollFd ready[] = {
                {fd, static_cast<short>(POLLIN | (output.empty() ? 0 : POLLOUT)), 0}
            };
            wait_sockets(ready, 1, 50);
            if (ready[0].revents & (POLLIN | POLLHUP)) {
                char data[1024];
                auto n = recv(fd, data, sizeof(data), 0);
                if (n > 0) active = lines(input, data, n, [](const std::string& line) {
                    std::cout << line << '\n';
                });
                else if (n == 0 || (!retry_later())) active = false;
            }
            if (ready[0].revents & (POLLERR | POLLNVAL)) active = false;
            if (active && ready[0].revents & POLLOUT && !output.empty()) {
                auto n = socket_send(fd, output.data(), output.size());
                if (n > 0) output.erase(0, n);
                else if (n == 0 || (!retry_later())) active = false;
            }
            if (active && !quitting) {
                char data[16384];
                int n = read_input(data, sizeof(data));
                if (n == 0) quitting = true;
                else if (n > 0 && !lines(keyboard, data, n, [&](const std::string& message) {
                    if (quitting) return;
                    if (message == "/quit") quitting = true;
                    else output += message + "\n";
                })) { std::cout << "Message too long\n"; quitting = true; }
            }
        }
        shutdown(fd, shutdown_both);
        close_socket(fd);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
