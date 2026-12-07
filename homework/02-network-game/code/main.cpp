#include "tcp.hpp"
#include <iostream>
#include <array>
#include <stdexcept>
int choice(const std::string& s) {
    if (s != "1" && s != "2" && s != "3") throw std::runtime_error("Choose 1, 2 or 3");
    return s[0] - '1';
}
int main(int argc, char** argv) {
    try {
        std::cout << std::unitbuf;
        std::string mode = argc > 1 ? argv[1] : "client";
        auto port = static_cast<std::uint16_t>(argc > 2 ? std::stoi(argv[2]) : 55102);
        if (mode == "server") {
            TcpServer server("127.0.0.1", port);
            std::cout << "Waiting for two players: " << port << '\n';
            auto first = server.accept(); std::cout << "Player 1 connected\n";
            auto second = server.accept(); std::cout << "Player 2 connected\n";
            std::string a, b;
            if (!first.receive(a) || !second.receive(b)) throw std::runtime_error("Player disconnected");
            int x = choice(a), y = choice(b);
            std::array<std::string,3> labels{"Rock", "Scissors", "Paper"};
            std::cout << "Player 1: " << labels[x] << "; player 2: " << labels[y] << '\n';
            bool win = (x + 1) % 3 == y;
            first.send(std::string(x == y ? "Tie" : win ? "Win" : "Loss"));
            second.send(std::string(x == y ? "Tie" : win ? "Loss" : "Win"));
            std::cout << "Result sent to both players\n";
        } else if (mode == "client") {
            std::cout << "1 - Rock, 2 - Scissors, 3 - Paper: ";
            std::string selected; std::getline(std::cin, selected); choice(selected);
            TcpClient client("127.0.0.1", port); client.send(selected);
            std::string result;
            if (!client.receive(result)) throw std::runtime_error("No result");
            std::cout << "Result: " << result << '\n';
        } else throw std::runtime_error("Use server or client");
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
