#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class TcpServer;
class TcpSocket {
public:
    ~TcpSocket();
    TcpSocket(TcpSocket&&) noexcept;
    TcpSocket& operator=(TcpSocket&&) noexcept;
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;
    void send(const std::string& value);
    void send(const std::vector<std::uint8_t>& value);
    bool receive(std::string& value);
    bool receive(std::vector<std::uint8_t>& value);
protected:
    TcpSocket();
    void connectTo(const std::string& address, std::uint16_t port);
    void listenOn(const std::string& address, std::uint16_t port);
    TcpSocket acceptConnection();
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
class TcpClient : private TcpSocket {
public:
    TcpClient(const std::string& address, std::uint16_t port) { connectTo(address, port); }
    using TcpSocket::send;
    using TcpSocket::receive;
};
class TcpServer : private TcpSocket {
public:
    TcpServer(const std::string& address, std::uint16_t port) { listenOn(address, port); }
    TcpSocket accept() { return acceptConnection(); }
};
