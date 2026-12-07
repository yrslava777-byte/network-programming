#include "tcp.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <cstring>
#include <cerrno>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using Handle = SOCKET;
constexpr Handle invalid = INVALID_SOCKET;
struct Runtime {
    Runtime() { WSADATA d{}; if (WSAStartup(MAKEWORD(2,2), &d)) throw std::runtime_error("WSAStartup"); }
    ~Runtime() { WSACleanup(); }
};
void release(Handle h) { closesocket(h); }
bool interrupted() { return WSAGetLastError() == WSAEINTR; }
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <signal.h>
using Handle = int;
constexpr Handle invalid = -1;
struct Runtime { Runtime() { signal(SIGPIPE, SIG_IGN); } };
void release(Handle h) { close(h); }
bool interrupted() { return errno == EINTR; }
#endif
struct TcpSocket::Impl {
    Handle fd = invalid;
    Impl() { static Runtime runtime; }
    ~Impl() { if (fd != invalid) release(fd); }
};
TcpSocket::TcpSocket() : impl(std::make_unique<Impl>()) {}
TcpSocket::~TcpSocket() = default;
TcpSocket::TcpSocket(TcpSocket&&) noexcept = default;
TcpSocket& TcpSocket::operator=(TcpSocket&&) noexcept = default;
namespace {
sockaddr_in addressOf(const std::string& ip, std::uint16_t port) {
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &a.sin_addr) != 1) throw std::runtime_error("Invalid IPv4 address");
    return a;
}
void writeAll(Handle fd, const char* data, std::size_t count) {
    while (count) {
        int n = static_cast<int>(::send(fd, data, static_cast<int>(std::min<std::size_t>(count, 65536)), 0));
        if (n < 0 && interrupted()) continue;
        if (n <= 0) throw std::runtime_error("Send failed");
        data += n; count -= n;
    }
}
bool readAll(Handle fd, char* data, std::size_t count, bool allowEnd) {
    std::size_t done = 0;
    while (done < count) {
        int n = static_cast<int>(::recv(fd, data + done, static_cast<int>(std::min<std::size_t>(count - done, 65536)), 0));
        if (n < 0 && interrupted()) continue;
        if (!n && !done && allowEnd) return false;
        if (n <= 0) throw std::runtime_error("Incomplete message or receive failed");
        done += n;
    }
    return true;
}
}
void TcpSocket::connectTo(const std::string& ip, std::uint16_t port) {
    impl->fd = socket(AF_INET, SOCK_STREAM, 0);
    if (impl->fd == invalid) throw std::runtime_error("Socket failed");
    auto a = addressOf(ip, port);
    if (::connect(impl->fd, reinterpret_cast<sockaddr*>(&a), sizeof(a))) throw std::runtime_error("Connect failed");
}
void TcpSocket::listenOn(const std::string& ip, std::uint16_t port) {
    impl->fd = socket(AF_INET, SOCK_STREAM, 0);
    if (impl->fd == invalid) throw std::runtime_error("Socket failed");
    int yes = 1;
    setsockopt(impl->fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
    auto a = addressOf(ip, port);
    if (::bind(impl->fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) || ::listen(impl->fd, 16))
        throw std::runtime_error("Bind or listen failed");
}
TcpSocket TcpSocket::acceptConnection() {
    TcpSocket result;
    do { result.impl->fd = ::accept(impl->fd, nullptr, nullptr); } while (result.impl->fd == invalid && interrupted());
    if (result.impl->fd == invalid) throw std::runtime_error("Accept failed");
    return result;
}
void TcpSocket::send(const std::vector<std::uint8_t>& value) {
    if (value.size() > 1048576) throw std::runtime_error("Message too large");
    std::uint32_t count = htonl(static_cast<std::uint32_t>(value.size()));
    writeAll(impl->fd, reinterpret_cast<const char*>(&count), sizeof(count));
    writeAll(impl->fd, reinterpret_cast<const char*>(value.data()), value.size());
}
void TcpSocket::send(const std::string& value) { send(std::vector<std::uint8_t>(value.begin(), value.end())); }
bool TcpSocket::receive(std::vector<std::uint8_t>& value) {
    std::uint32_t count = 0;
    if (!readAll(impl->fd, reinterpret_cast<char*>(&count), sizeof(count), true)) return false;
    count = ntohl(count);
    if (count > 1048576) throw std::runtime_error("Message too large");
    value.resize(count);
    if (count) readAll(impl->fd, reinterpret_cast<char*>(value.data()), count, false);
    return true;
}
bool TcpSocket::receive(std::string& value) {
    std::vector<std::uint8_t> bytes;
    if (!receive(bytes)) return false;
    value.assign(bytes.begin(), bytes.end()); return true;
}
