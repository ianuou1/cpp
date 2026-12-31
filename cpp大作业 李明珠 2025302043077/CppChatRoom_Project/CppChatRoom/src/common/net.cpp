#include "chat/net.hpp"
#include "chat/protocol.hpp"
#include <cstring>

namespace chat {
SocketRuntime::SocketRuntime() {
#ifdef _WIN32
    WSADATA data{};
    initialized_ = WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    initialized_ = true;
#endif
}
SocketRuntime::~SocketRuntime() {
#ifdef _WIN32
    if (initialized_) WSACleanup();
#endif
}

void closeSocket(socket_t socket) {
    if (socket == invalid_socket_value) return;
#ifdef _WIN32
    closesocket(socket);
#else
    ::shutdown(socket, SHUT_RDWR);
    ::close(socket);
#endif
}

bool sendLine(socket_t socket, const std::string& line, std::mutex* writeMutex) {
    std::unique_lock<std::mutex> lock;
    if (writeMutex) lock = std::unique_lock<std::mutex>(*writeMutex);
    std::size_t sent = 0;
    while (sent < line.size()) {
#ifdef _WIN32
        int count = ::send(socket, line.data() + sent,
                           static_cast<int>(line.size() - sent), 0);
#else
        ssize_t count = ::send(socket, line.data() + sent, line.size() - sent, 0);
#endif
        if (count <= 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

bool receiveLine(socket_t socket, std::string& line) {
    line.clear();
    char ch = '\0';
    while (true) {
#ifdef _WIN32
        int count = ::recv(socket, &ch, 1, 0);
#else
        ssize_t count = ::recv(socket, &ch, 1, 0);
#endif
        if (count <= 0) return false;
        if (ch == '\n') return true;
        if (ch != '\r') {
            if (line.size() >= 8192) return false;
            line.push_back(ch);
        }
    }
}

socket_t connectTo(const std::string& host, std::uint16_t port) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* result = nullptr;
    const std::string service = std::to_string(port);
    if (getaddrinfo(host.c_str(), service.c_str(), &hints, &result) != 0) {
        return invalid_socket_value;
    }
    socket_t connected = invalid_socket_value;
    for (addrinfo* item = result; item; item = item->ai_next) {
        socket_t candidate = ::socket(item->ai_family, item->ai_socktype, item->ai_protocol);
        if (candidate == invalid_socket_value) continue;
        if (::connect(candidate, item->ai_addr,
                      static_cast<int>(item->ai_addrlen)) == 0) {
            connected = candidate;
            break;
        }
        closeSocket(candidate);
    }
    freeaddrinfo(result);
    return connected;
}
}
