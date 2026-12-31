#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace chat {
std::string nowText();
std::string hashPassword(const std::string& password);
bool validUsername(const std::string& username);
bool validPassword(const std::string& password);
std::string trim(const std::string& value);
std::vector<std::string> split(const std::string& value, char delimiter);
std::string lower(const std::string& value);
std::string shorten(const std::string& value, std::size_t maxLength);
}
