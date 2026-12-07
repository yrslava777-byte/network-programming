#include "tcp.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
struct Request { std::string name, problem; int priority; double hours; };
std::string serialize(const Request& r) {
    std::ostringstream s; s.imbue(std::locale::classic());
    s << std::quoted(r.name) << ' ' << std::quoted(r.problem) << ' ' << r.priority << ' '
      << std::setprecision(17) << r.hours;
    return s.str();
}
Request deserialize(const std::string& text) {
    Request r; std::istringstream s(text); s.imbue(std::locale::classic());
    if (!(s >> std::quoted(r.name) >> std::quoted(r.problem) >> r.priority >> r.hours))
        throw std::runtime_error("Invalid request");
    s >> std::ws;
    if (!s.eof() || r.name.empty() || r.problem.empty() || r.priority < 1 || r.priority > 3
        || !std::isfinite(r.hours) || r.hours <= 0) throw std::runtime_error("Invalid request fields");
    return r;
}
std::string format(const Request& r) {
    std::ostringstream s;
    s << "Applicant: " << r.name << "\nProblem: " << r.problem << "\nPriority: " << r.priority
      << "\nResolution time: " << r.hours << " hours\n";
    return s.str();
}
int main(int argc, char** argv) {
    try {
        std::cout << std::unitbuf;
        std::string mode = argc > 1 ? argv[1] : "client";
        auto port = static_cast<std::uint16_t>(argc > 2 ? std::stoi(argv[2]) : 55103);
        if (mode == "server") {
            TcpServer server("127.0.0.1", port);
            std::cout << "Support server ready: " << port << '\n';
            auto client = server.accept(); std::string text;
            if (!client.receive(text)) throw std::runtime_error("No request");
            auto r = deserialize(text); auto result = format(r); std::cout << result;
            std::ofstream file("requests.txt", std::ios::app);
            if (!(file << result << "---\n")) throw std::runtime_error("Cannot save file");
            file.close(); client.send(std::string("Request saved to requests.txt"));
        } else if (mode == "client") {
            Request r; std::string priority, hours;
            std::cout << "Applicant: "; std::getline(std::cin, r.name);
            std::cout << "Problem: "; std::getline(std::cin, r.problem);
            std::cout << "Priority (1 low, 2 normal, 3 high): "; std::getline(std::cin, priority);
            std::cout << "Resolution time in hours (e.g. 1.5): "; std::getline(std::cin, hours);
            std::size_t p, h; r.priority = std::stoi(priority, &p); r.hours = std::stod(hours, &h);
            if (p != priority.size() || h != hours.size()) throw std::runtime_error("Invalid number");
            auto text = serialize(r); deserialize(text);
            TcpClient client("127.0.0.1", port); client.send(text);
            std::string reply;
            if (!client.receive(reply)) throw std::runtime_error("No acknowledgement");
            std::cout << reply << '\n';
        } else throw std::runtime_error("Use server or client");
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
