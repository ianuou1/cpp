#pragma once
#include "chat/common.hpp"
#include <string>
#include <vector>

namespace chat {
std::string encodeField(const std::string& value);
std::string decodeField(const std::string& value);
std::string pack(const std::string& command, const std::vector<std::string>& args = {});
bool unpack(const std::string& line, ProtocolMessage& out);
std::vector<std::string> splitRaw(const std::string& line, char delimiter);
}
