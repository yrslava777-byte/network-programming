#include "tcp.hpp"
#include <iostream>
#include <stdexcept>
int main(int argc, char** argv) {
    try {
        std::cout << std::unitbuf;
        std::string mode = argc > 1 ? argv[1] : "client";
        auto port = static_cast<std::uint16_t>(argc > 2 ? std::stoi(argv[2]) : 55101);
        if (mode == "server") {
            TcpServer server("127.0.0.1", port);
            std::cout << "Server ready: " << port << '\n';
            auto peer = server.accept();
            std::string text;
            if (!peer.receive(text)) throw std::runtime_error("No text");
            std::cout << "Received string: " << text << '\n';
            peer.send("Echo: " + text);
            std::vector<std::uint8_t> data;
            if (!peer.receive(data)) throw std::runtime_error("No bytes");
            std::cout << "Received vector: ";
            for (auto v : data) std::cout << static_cast<int>(v) << ' ';
            std::cout << '\n'; peer.send(data);
        } else if (mode == "client") {
            TcpClient client("127.0.0.1", port);
            client.send(std::string("Hello TCP"));
            std::string reply; client.receive(reply); std::cout << reply << '\n';
            client.send(std::vector<std::uint8_t>{1,2,3,255});
            std::vector<std::uint8_t> data; client.receive(data);
            std::cout << "Vector echoed: ";
            for (auto v : data) std::cout << static_cast<int>(v) << ' ';
            std::cout << '\n';
        } else throw std::runtime_error("Use server or client");
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
