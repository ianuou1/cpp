#pragma once
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <cstdint>

namespace chat {
enum class Role { User, Admin };
enum class MessageType { Group, Private };

struct User {
    std::string username;
    std::string passwordHash;
    Role role{Role::User};
};

struct Message {
    std::uint64_t id{0};
    std::string timestamp;
    MessageType type{MessageType::Group};
    std::string sender;
    std::string recipient;
    std::string content;
};

struct ProtocolMessage {
    std::string command;
    std::vector<std::string> args;
};

std::string roleToString(Role role);
Role stringToRole(const std::string& value);
std::string messageTypeToString(MessageType type);
MessageType stringToMessageType(const std::string& value);
}
