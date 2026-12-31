#pragma once
#include "chat/net.hpp"
#include "chat/storage.hpp"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace chat {
class ChatServer {
public:
    ChatServer(std::uint16_t port, std::string dataDirectory);
    ~ChatServer();
    bool run();
    void stop();
private:
    struct Session {
        socket_t socket{invalid_socket_value};
        std::string username;
        bool authenticated{false};
        std::mutex writeMutex;
    };

    std::uint16_t port_;
    Storage storage_;
    socket_t listenSocket_{invalid_socket_value};
    std::atomic<bool> running_{false};
    std::mutex sessionsMutex_;
    std::map<std::string, std::shared_ptr<Session>> sessions_;
    std::mutex workersMutex_;
    std::vector<std::thread> workers_;

    void acceptLoop();
    void clientLoop(const std::shared_ptr<Session>& session);
    void handle(const std::shared_ptr<Session>& session, const ProtocolMessage& request);
    void send(const std::shared_ptr<Session>& session,
              const std::string& command,
              const std::vector<std::string>& args = {});
    void broadcast(const std::string& command, const std::vector<std::string>& args);
    void removeSession(const std::shared_ptr<Session>& session);
    bool isOnline(const std::string& username);
    std::vector<std::string> onlineNames();
};
}
