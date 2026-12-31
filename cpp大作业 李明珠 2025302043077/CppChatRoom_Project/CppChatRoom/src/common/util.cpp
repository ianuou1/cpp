#include "chat/util.hpp"
#include "chat/common.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace chat {
std::string roleToString(Role role) {
    return role == Role::Admin ? "admin" : "user";
}
Role stringToRole(const std::string& value) {
    return value == "admin" ? Role::Admin : Role::User;
}
std::string messageTypeToString(MessageType type) {
    return type == MessageType::Private ? "private" : "group";
}
MessageType stringToMessageType(const std::string& value) {
    return value == "private" ? MessageType::Private : MessageType::Group;
}

std::string nowText() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t value = std::chrono::system_clock::to_time_t(now);
    std::tm tmValue{};
#ifdef _WIN32
    localtime_s(&tmValue, &value);
#else
    localtime_r(&value, &tmValue);
#endif
    std::ostringstream out;
    out << std::put_time(&tmValue, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

// Demonstration hash only. Replace with Argon2/bcrypt/PBKDF2 in production.
std::string hashPassword(const std::string& password) {
    std::uint64_t hash = 1469598103934665603ULL;
    for (unsigned char c : password) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    std::ostringstream out;
    out << std::hex << hash;
    return out.str();
}

bool validUsername(const std::string& username) {
    if (username.size() < 3 || username.size() > 20) return false;
    return std::all_of(username.begin(), username.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '_' || c == '-';
    });
}
bool validPassword(const std::string& password) {
    return password.size() >= 6 && password.size() <= 64;
}
std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}
std::vector<std::string> split(const std::string& value, char delimiter) {
    std::vector<std::string> result;
    std::string item;
    std::istringstream input(value);
    while (std::getline(input, item, delimiter)) result.push_back(item);
    if (!value.empty() && value.back() == delimiter) result.emplace_back();
    return result;
}
std::string lower(const std::string& value) {
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}
std::string shorten(const std::string& value, std::size_t maxLength) {
    if (value.size() <= maxLength) return value;
    if (maxLength <= 3) return value.substr(0, maxLength);
    return value.substr(0, maxLength - 3) + "...";
}
}
