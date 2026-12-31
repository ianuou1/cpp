#pragma once
#include <string>
#include <mutex>
#include <cstdint>

#ifdef _WIN32
#  include <winsock2.h>
#  include <ws2tcpip.h>
using socket_t = SOCKET;
constexpr socket_t invalid_socket_value = INVALID_SOCKET;
#else
#  include <sys/types.h>
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <arpa/inet.h>
#  include <unistd.h>
#  include <netdb.h>
using socket_t = int;
constexpr socket_t invalid_socket_value = -1;
#endif

namespace chat {
class SocketRuntime {
public:
    SocketRuntime();
    ~SocketRuntime();
    SocketRuntime(const SocketRuntime&) = delete;
    SocketRuntime& operator=(const SocketRuntime&) = delete;
private:
    bool initialized_{false};
};

void closeSocket(socket_t socket);
bool sendLine(socket_t socket, const std::string& line, std::mutex* writeMutex = nullptr);
bool receiveLine(socket_t socket, std::string& line);
socket_t connectTo(const std::string& host, std::uint16_t port);
}
