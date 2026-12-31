#include "chat/storage.hpp"
#include "chat/protocol.hpp"
#include "chat/util.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace chat {
Storage::Storage(std::string directory)
    : directory_(std::move(directory)),
      usersFile_(directory_ + "/users.db"),
      messagesFile_(directory_ + "/messages.db") {}

bool Storage::ensureDirectory(std::string& error) {
    try {
        std::filesystem::create_directories(directory_);
        return true;
    } catch (const std::exception& ex) {
        error = ex.what();
        return false;
    }
}

bool Storage::initialize(std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ensureDirectory(error)) return false;
    if (!std::filesystem::exists(usersFile_)) {
        std::ofstream file(usersFile_);
        if (!file) { error = "cannot create users database"; return false; }
    }
    if (!std::filesystem::exists(messagesFile_)) {
        std::ofstream file(messagesFile_);
        if (!file) { error = "cannot create messages database"; return false; }
    }
    auto users = loadUsersUnlocked();
    bool hasAdmin = false;
    for (const auto& user : users) {
        if (user.role == Role::Admin) hasAdmin = true;
    }
    if (!hasAdmin) {
        std::ofstream file(usersFile_, std::ios::app);
        file << "admin|" << hashPassword("admin123") << "|admin\n";
    }
    return true;
}

std::vector<User> Storage::loadUsersUnlocked() {
    std::vector<User> users;
    std::ifstream file(usersFile_);
    std::string line;
    while (std::getline(file, line)) {
        ProtocolMessage row;
        if (!unpack(line, row) || row.command.empty() || row.args.size() < 2) continue;
        User user;
        user.username = row.command;
        user.passwordHash = row.args[0];
        user.role = stringToRole(row.args[1]);
        users.push_back(user);
    }
    return users;
}

bool Storage::addUser(const User& user, std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& existing : loadUsersUnlocked()) {
        if (existing.username == user.username) {
            error = "username already exists";
            return false;
        }
    }
    std::ofstream file(usersFile_, std::ios::app);
    if (!file) { error = "cannot open users database"; return false; }
    file << encodeField(user.username) << "|" << encodeField(user.passwordHash)
         << "|" << roleToString(user.role) << "\n";
    return static_cast<bool>(file);
}

bool Storage::findUser(const std::string& username, User& user) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& item : loadUsersUnlocked()) {
        if (item.username == username) { user = item; return true; }
    }
    return false;
}

std::vector<Message> Storage::loadMessagesUnlocked() {
    std::vector<Message> messages;
    std::ifstream file(messagesFile_);
    std::string line;
    while (std::getline(file, line)) {
        const auto fields = split(line, '|');
        if (fields.size() != 6) continue;
        try {
            Message message;
            message.id = std::stoull(fields[0]);
            message.timestamp = decodeField(fields[1]);
            message.type = stringToMessageType(fields[2]);
            message.sender = decodeField(fields[3]);
            message.recipient = decodeField(fields[4]);
            message.content = decodeField(fields[5]);
            messages.push_back(message);
        } catch (...) {
            continue;
        }
    }
    return messages;
}

bool Storage::appendMessage(const Message& message, std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream file(messagesFile_, std::ios::app);
    if (!file) { error = "cannot open message database"; return false; }
    file << message.id << "|" << encodeField(message.timestamp) << "|"
         << messageTypeToString(message.type) << "|" << encodeField(message.sender)
         << "|" << encodeField(message.recipient) << "|"
         << encodeField(message.content) << "\n";
    if (!file) { error = "failed to write message"; return false; }
    return true;
}

std::vector<Message> Storage::historyFor(const std::string& username,
                                         const std::string& scope,
                                         const std::string& peer,
                                         std::size_t limit) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto all = loadMessagesUnlocked();
    std::vector<Message> result;
    for (const auto& message : all) {
        bool match = false;
        if (scope == "group") {
            match = message.type == MessageType::Group;
        } else if (scope == "private") {
            match = message.type == MessageType::Private &&
                ((message.sender == username && message.recipient == peer) ||
                 (message.sender == peer && message.recipient == username));
        } else {
            match = message.type == MessageType::Group ||
                (message.type == MessageType::Private &&
                 (message.sender == username || message.recipient == username));
        }
        if (match) result.push_back(message);
    }
    if (result.size() > limit) {
        result.erase(result.begin(), result.end() - static_cast<long>(limit));
    }
    return result;
}

bool Storage::saveMessagesUnlocked(const std::vector<Message>& messages,
                                   std::string& error) {
    std::ofstream file(messagesFile_, std::ios::trunc);
    if (!file) { error = "cannot rewrite message database"; return false; }
    for (const auto& message : messages) {
        file << message.id << "|" << encodeField(message.timestamp) << "|"
             << messageTypeToString(message.type) << "|"
             << encodeField(message.sender) << "|"
             << encodeField(message.recipient) << "|"
             << encodeField(message.content) << "\n";
    }
    return static_cast<bool>(file);
}

bool Storage::clearHistory(const std::string& username,
                           const std::string& scope,
                           const std::string& peer,
                           std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto all = loadMessagesUnlocked();
    std::vector<Message> kept;
    for (const auto& message : all) {
        bool remove = false;
        if (scope == "group") {
            remove = message.type == MessageType::Group;
        } else if (scope == "private") {
            remove = message.type == MessageType::Private &&
                ((message.sender == username && message.recipient == peer) ||
                 (message.sender == peer && message.recipient == username));
        } else {
            remove = message.type == MessageType::Group ||
                (message.type == MessageType::Private &&
                 (message.sender == username || message.recipient == username));
        }
        if (!remove) kept.push_back(message);
    }
    return saveMessagesUnlocked(kept, error);
}
}
