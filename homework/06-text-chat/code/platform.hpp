#pragma once
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif
using Socket = SOCKET;
using PollFd = WSAPOLLFD;
inline constexpr Socket invalid_socket = INVALID_SOCKET;
inline constexpr int shutdown_both = SD_BOTH;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
using PollFd = pollfd;
inline constexpr Socket invalid_socket = -1;
inline constexpr int shutdown_both = SHUT_RDWR;
#endif

struct Network {
    Network() {
#ifdef _WIN32
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
            throw std::runtime_error("WSAStartup failed");
        SetConsoleCP(CP_UTF8);
        SetConsoleOutputCP(CP_UTF8);
        _setmode(_fileno(stdin), _O_BINARY);
#endif
    }
    ~Network() {
#ifdef _WIN32
        WSACleanup();
#endif
    }
};
inline void close_socket(Socket fd) {
#ifdef _WIN32
    closesocket(fd);
#else
    close(fd);
#endif
}
inline bool interrupted() {
#ifdef _WIN32
    return WSAGetLastError() == WSAEINTR;
#else
    return errno == EINTR;
#endif
}
inline bool retry_later() {
#ifdef _WIN32
    int error = WSAGetLastError();
    return error == WSAEWOULDBLOCK || error == WSAEINTR;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
#endif
}
inline int wait_sockets(PollFd* list, std::size_t count, int timeout) {
#ifdef _WIN32
    return WSAPoll(list, static_cast<ULONG>(count), timeout);
#else
    return poll(list, count, timeout);
#endif
}
inline void nonblocking(Socket fd) {
#ifdef _WIN32
    u_long enabled = 1;
    if (ioctlsocket(fd, FIONBIO, &enabled) != 0)
        throw std::runtime_error("ioctlsocket failed");
#else
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
        throw std::runtime_error("fcntl failed");
#endif
}
inline int socket_send(Socket fd, const char* data, std::size_t size) {
    return static_cast<int>(send(fd, data,
        static_cast<int>(std::min<std::size_t>(size, 65536)), 0));
}
inline int read_input(char* data, int size) {
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(input, &mode)) {
        static std::wstring line;
        static std::string pending;
        auto take = [&]() {
            int n = std::min(size, static_cast<int>(pending.size()));
            std::copy_n(pending.data(), n, data);
            pending.erase(0, n);
            return n;
        };
        if (!pending.empty()) return take();
        DWORD count = 0;
        GetNumberOfConsoleInputEvents(input, &count);
        while (count-- > 0) {
            INPUT_RECORD record{};
            DWORD read = 0, written = 0;
            if (!ReadConsoleInputW(input, &record, 1, &read)) return 0;
            if (record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown)
                continue;
            wchar_t ch = record.Event.KeyEvent.uChar.UnicodeChar;
            if (ch == 4 || ch == 26) return 0;
            if (ch == L'\r') {
                WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), L"\r\n", 2, &written, nullptr);
                line += L'\n';
                int bytes = WideCharToMultiByte(CP_UTF8, 0, line.data(),
                    static_cast<int>(line.size()), nullptr, 0, nullptr, nullptr);
                pending.resize(bytes);
                WideCharToMultiByte(CP_UTF8, 0, line.data(),
                    static_cast<int>(line.size()), pending.data(), bytes, nullptr, nullptr);
                line.clear();
                return take();
            }
            if (ch == L'\b') {
                if (!line.empty()) {
                    line.pop_back();
                    WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), L"\b \b", 3, &written, nullptr);
                }
            } else if (ch >= 32 && line.size() < 4096) {
                line += ch;
                WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), &ch, 1, &written, nullptr);
            }
        }
        return -1;
    }
    if (GetFileType(input) == FILE_TYPE_PIPE) {
        DWORD available = 0;
        if (!PeekNamedPipe(input, nullptr, 0, nullptr, &available, nullptr)) return 0;
        if (!available) return -1;
        size = std::min(size, static_cast<int>(available));
    }
    return _read(_fileno(stdin), data, size);
#else
    pollfd input{STDIN_FILENO, POLLIN, 0};
    if (poll(&input, 1, 0) <= 0) return -1;
    return static_cast<int>(read(STDIN_FILENO, data, size));
#endif
}
