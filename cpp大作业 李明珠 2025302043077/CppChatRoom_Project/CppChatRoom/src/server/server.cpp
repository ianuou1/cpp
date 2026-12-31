#include "chat/server.hpp"
#include "chat/protocol.hpp"
#include "chat/util.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>

namespace chat {
namespace {
std::atomic<std::uint64_t> nextMessageId{1};
std::string join(const std::vector<std::string>& values, const std::string& separator) {
    std::ostringstream out;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out << separator;
        out << values[i];
    }
    return out.str();
}
}

ChatServer::ChatServer(std::uint16_t port, std::string dataDirectory)
    : port_(port), storage_(std::move(dataDirectory)) {}

ChatServer::~ChatServer() {
    stop();
    for (auto& worker : workers_) {
        if (worker.joinable()) worker.join();
    }
}

bool ChatServer::run() {
    std::string error;
    if (!storage_.initialize(error)) {
        std::cerr << "Storage initialization failed: " << error << "\n";
        return false;
    }
    listenSocket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket_ == invalid_socket_value) {
        std::cerr << "Cannot create socket\n";
        return false;
    }
    int reuse = 1;
#ifdef _WIN32
    setsockopt(listenSocket_, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#else
    setsockopt(listenSocket_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port_);
    if (::bind(listenSocket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "Bind failed; port may be occupied\n";
        closeSocket(listenSocket_);
        listenSocket_ = invalid_socket_value;
        return false;
    }
    if (::listen(listenSocket_, 32) < 0) {
        std::cerr << "Listen failed\n";
        closeSocket(listenSocket_);
        listenSocket_ = invalid_socket_value;
        return false;
    }
    running_ = true;
    std::cout << "Chat server listening on port " << port_ << "\n"
              << "Default administrator: admin / admin123\n";
    acceptLoop();
    return true;
}

void ChatServer::stop() {
    if (!running_.exchange(false)) return;
    if (listenSocket_ != invalid_socket_value) {
        closeSocket(listenSocket_);
        listenSocket_ = invalid_socket_value;
    }
    std::lock_guard<std::mutex> lock(sessionsMutex_);
    for (auto& item : sessions_) closeSocket(item.second->socket);
    sessions_.clear();
}

void ChatServer::acceptLoop() {
    while (running_) {
        sockaddr_in clientAddress{};
#ifdef _WIN32
        int length = sizeof(clientAddress);
#else
        socklen_t length = sizeof(clientAddress);
#endif
        socket_t client = ::accept(listenSocket_,
            reinterpret_cast<sockaddr*>(&clientAddress), &length);
        if (client == invalid_socket_value) {
            if (!running_) break;
            continue;
        }
        auto session = std::make_shared<Session>();
        session->socket = client;
        std::lock_guard<std::mutex> lock(workersMutex_);
        workers_.emplace_back([this, session] { clientLoop(session); });
    }
}

void ChatServer::clientLoop(const std::shared_ptr<Session>& session) {
    send(session, "INFO", {"Connected. Register or login to continue."});
    std::string line;
    while (running_ && receiveLine(session->socket, line)) {
        ProtocolMessage request;
        if (!unpack(line, request)) {
            send(session, "ERROR", {"Malformed protocol message"});
            continue;
        }
        handle(session, request);
        if (!session->authenticated && request.command == "QUIT") break;
    }
    removeSession(session);
}

void ChatServer::send(const std::shared_ptr<Session>& session,
                      const std::string& command,
                      const std::vector<std::string>& args) {
    if (session && session->socket != invalid_socket_value) {
        sendLine(session->socket, pack(command, args), &session->writeMutex);
    }
}

void ChatServer::broadcast(const std::string& command,
                           const std::vector<std::string>& args) {
    std::vector<std::shared_ptr<Session>> targets;
    {
        std::lock_guard<std::mutex> lock(sessionsMutex_);
        for (const auto& item : sessions_) targets.push_back(item.second);
    }
    for (const auto& target : targets) send(target, command, args);
}

bool ChatServer::isOnline(const std::string& username) {
    std::lock_guard<std::mutex> lock(sessionsMutex_);
    return sessions_.find(username) != sessions_.end();
}

std::vector<std::string> ChatServer::onlineNames() {
    std::lock_guard<std::mutex> lock(sessionsMutex_);
    std::vector<std::string> names;
    for (const auto& item : sessions_) names.push_back(item.first);
    std::sort(names.begin(), names.end());
    return names;
}

void ChatServer::removeSession(const std::shared_ptr<Session>& session) {
    if (!session) return;
    std::string username = session->username;
    if (session->authenticated) {
        {
            std::lock_guard<std::mutex> lock(sessionsMutex_);
            auto it = sessions_.find(username);
            if (it != sessions_.end() && it->second == session) sessions_.erase(it);
        }
        broadcast("NOTICE", {username + " left the chat"});
    }
    closeSocket(session->socket);
    session->socket = invalid_socket_value;
    session->authenticated = false;
}

void ChatServer::handle(const std::shared_ptr<Session>& session,
                        const ProtocolMessage& request) {
    const auto arg = [&](std::size_t index) -> std::string {
        return index < request.args.size() ? request.args[index] : "";
    };

    if (request.command == "REGISTER") {
        const std::string username = arg(0), password = arg(1);
        if (!validUsername(username)) {
            send(session, "ERROR", {"Username must be 3-20 letters, digits, _ or -"});
            return;
        }
        if (!validPassword(password)) {
            send(session, "ERROR", {"Password must contain 6-64 characters"});
            return;
        }
        User user{username, hashPassword(password), Role::User};
        std::string error;
        if (!storage_.addUser(user, error)) {
            send(session, "ERROR", {error});
            return;
        }
        send(session, "OK", {"Registration successful. Please login."});
        return;
    }

    if (request.command == "LOGIN") {
        if (session->authenticated) {
            send(session, "ERROR", {"Already logged in"});
            return;
        }
        const std::string username = arg(0), password = arg(1);
        User user;
        if (!storage_.findUser(username, user) || user.passwordHash != hashPassword(password)) {
            send(session, "ERROR", {"Invalid username or password"});
            return;
        }
        {
            std::lock_guard<std::mutex> lock(sessionsMutex_);
            if (sessions_.count(username)) {
                send(session, "ERROR", {"This account is already online"});
                return;
            }
            session->username = username;
            session->authenticated = true;
            sessions_[username] = session;
        }
        send(session, "LOGIN_OK", {username, roleToString(user.role)});
        broadcast("NOTICE", {username + " joined the chat"});
        return;
    }

    if (request.command == "QUIT") {
        send(session, "BYE", {"Goodbye"});
        removeSession(session);
        return;
    }

    if (!session->authenticated) {
        send(session, "ERROR", {"Please login first"});
        return;
    }

    if (request.command == "GROUP") {
        const std::string content = trim(arg(0));
        if (content.empty()) { send(session, "ERROR", {"Message cannot be empty"}); return; }
        if (content.size() > 2000) { send(session, "ERROR", {"Message is too long (max 2000)"}); return; }
        Message message{nextMessageId++, nowText(), MessageType::Group,
                        session->username, "*", content};
        std::string error;
        if (!storage_.appendMessage(message, error)) {
            send(session, "ERROR", {error}); return;
        }
        broadcast("GROUP_MSG", {message.timestamp, message.sender, message.content});
        return;
    }

    if (request.command == "PRIVATE") {
        const std::string targetName = arg(0);
        const std::string content = trim(arg(1));
        if (targetName == session->username) { send(session, "ERROR", {"Cannot send a private message to yourself"}); return; }
        if (content.empty()) { send(session, "ERROR", {"Message cannot be empty"}); return; }
        if (content.size() > 2000) { send(session, "ERROR", {"Message is too long (max 2000)"}); return; }
        User targetUser;
        if (!storage_.findUser(targetName, targetUser)) { send(session, "ERROR", {"User does not exist"}); return; }
        Message message{nextMessageId++, nowText(), MessageType::Private,
                        session->username, targetName, content};
        std::string error;
        if (!storage_.appendMessage(message, error)) { send(session, "ERROR", {error}); return; }
        std::shared_ptr<Session> target;
        {
            std::lock_guard<std::mutex> lock(sessionsMutex_);
            auto it = sessions_.find(targetName);
            if (it != sessions_.end()) target = it->second;
        }
        send(session, "PRIVATE_SENT", {message.timestamp, targetName, content});
        if (target) send(target, "PRIVATE_MSG", {message.timestamp, session->username, content});
        else send(session, "INFO", {"Recipient is offline; message saved in history."});
        return;
    }

    if (request.command == "ONLINE") {
        User user;
        storage_.findUser(session->username, user);
        if (user.role != Role::Admin) { send(session, "ERROR", {"Administrator permission required"}); return; }
        const auto names = onlineNames();
        send(session, "ONLINE_LIST", {std::to_string(names.size()), join(names, ", ")});
        return;
    }

    if (request.command == "HISTORY") {
        const std::string scope = arg(0);
        const std::string peer = arg(1);
        std::size_t limit = 50;
        try { if (!arg(2).empty()) limit = std::min<std::size_t>(200, std::stoul(arg(2))); }
        catch (...) { limit = 50; }
        if (scope != "all" && scope != "group" && scope != "private") {
            send(session, "ERROR", {"History scope must be all, group or private"}); return;
        }
        if (scope == "private" && peer.empty()) {
            send(session, "ERROR", {"Private history requires a peer username"}); return;
        }
        const auto messages = storage_.historyFor(session->username, scope, peer, limit);
        send(session, "HISTORY_BEGIN", {std::to_string(messages.size())});
        for (const auto& message : messages) {
            send(session, "HISTORY_ITEM", {message.timestamp,
                messageTypeToString(message.type), message.sender,
                message.recipient, message.content});
        }
        send(session, "HISTORY_END", {});
        return;
    }

    if (request.command == "CLEAR_HISTORY") {
        const std::string scope = arg(0), peer = arg(1);
        if (scope != "all" && scope != "group" && scope != "private") {
            send(session, "ERROR", {"Invalid history scope"}); return;
        }
        if (scope == "private" && peer.empty()) {
            send(session, "ERROR", {"Private history requires a peer username"}); return;
        }
        std::string error;
        if (!storage_.clearHistory(session->username, scope, peer, error)) {
            send(session, "ERROR", {error}); return;
        }
        send(session, "OK", {"Selected history has been deleted"});
        return;
    }

    if (request.command == "HELP") {
        send(session, "HELP_TEXT", {
            "GROUP <text> | PRIVATE <username> <text> | ONLINE(admin) | "
            "HISTORY all|group|private [peer] [limit] | "
            "CLEAR_HISTORY all|group|private [peer] | QUIT"
        });
        return;
    }

    send(session, "ERROR", {"Unknown command"});
}
}
