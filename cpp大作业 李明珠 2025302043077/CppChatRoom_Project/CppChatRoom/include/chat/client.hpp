#pragma once
#include "chat/net.hpp"
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace chat {
class ChatClient {
public:
    ChatClient(std::string host, std::uint16_t port);
    ~ChatClient();
    bool connect();
    void runConsole();
    void disconnect();
private:
    std::string host_;
    std::uint16_t port_;
    socket_t socket_{invalid_socket_value};
    std::atomic<bool> connected_{false};
    std::thread receiver_;
    std::mutex writeMutex_;
    void receiveLoop();
    bool sendCommand(const std::string& command,
                    const std::vector<std::string>& args = {});
    void printHelp() const;
    void processInput(const std::string& line);
};
}
