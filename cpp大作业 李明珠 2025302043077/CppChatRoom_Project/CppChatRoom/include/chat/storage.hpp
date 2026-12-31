#pragma once
#include "chat/common.hpp"
#include <mutex>
#include <string>
#include <vector>

namespace chat {
class Storage {
public:
    explicit Storage(std::string directory);
    bool initialize(std::string& error);
    bool addUser(const User& user, std::string& error);
    bool findUser(const std::string& username, User& user);
    bool appendMessage(const Message& message, std::string& error);
    std::vector<Message> historyFor(const std::string& username,
                                    const std::string& scope,
                                    const std::string& peer,
                                    std::size_t limit);
    bool clearHistory(const std::string& username,
                      const std::string& scope,
                      const std::string& peer,
                      std::string& error);
private:
    std::string directory_;
    std::string usersFile_;
    std::string messagesFile_;
    std::mutex mutex_;
    bool ensureDirectory(std::string& error);
    std::vector<User> loadUsersUnlocked();
    std::vector<Message> loadMessagesUnlocked();
    bool saveMessagesUnlocked(const std::vector<Message>& messages, std::string& error);
};
}
