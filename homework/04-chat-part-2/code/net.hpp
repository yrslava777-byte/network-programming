#pragma once
#include "platform.hpp"
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <functional>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

inline constexpr std::size_t limit = 4096;
inline volatile std::sig_atomic_t stopping = 0;
inline void stop(int) { stopping = 1; }
inline void setup() {
    static Network network;
#ifndef _WIN32
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    std::cout << std::unitbuf;
}
inline Socket socket_for(int port, bool server) {
    Socket fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == invalid_socket) throw std::runtime_error("socket failed");
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
    bool ok = server
        ? bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0
          && listen(fd, 16) == 0
        : connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0;
    if (!ok) { close_socket(fd); throw std::runtime_error("bind/listen/connect failed"); }
    return fd;
}
inline bool send_all(Socket fd, const std::string& data) {
    std::size_t offset = 0;
    while (offset < data.size()) {
        auto n = socket_send(fd, data.data() + offset, data.size() - offset);
        if (n < 0 && interrupted()) continue;
        if (n <= 0) return false;
        offset += static_cast<std::size_t>(n);
    }
    return true;
}
inline bool lines(std::string& buffer, const char* data, std::size_t n,
                  const std::function<void(const std::string&)>& action) {
    buffer.append(data, n);
    std::size_t end;
    while ((end = buffer.find('\n')) != std::string::npos) {
        if (end > limit) return false;
        std::string line = buffer.substr(0, end);
        buffer.erase(0, end + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        action(line);
    }
    return buffer.size() <= limit;
}
inline bool valid_name(const std::string& name) {
    return !name.empty() && name.size() <= 32
        && std::none_of(name.begin(), name.end(), [](unsigned char ch) {
            return ch < 32 || ch == 127;
        });
}
inline int port_from(int argc, char** argv, int default_port) {
    int port = argc > 1 ? std::stoi(argv[1]) : default_port;
    if (port < 1024 || port > 65535) throw std::runtime_error("Invalid port");
    return port;
}
inline std::string read_name() {
    std::string name;
    char data[16384];
    while (true) {
        int n = read_input(data, 1);
        if (n == 0) return {};
        if (n < 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            continue;
        }
        for (int i = 0; i < n; ++i) {
            if (data[i] == '\n') return name;
            if (data[i] != '\r') name += data[i];
            if (name.size() > 32) return {};
        }
    }
}
