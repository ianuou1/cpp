#include "chat/protocol.hpp"
#include <sstream>
#include <iomanip>
#include <cctype>

namespace chat {
std::string encodeField(const std::string& value) {
    std::ostringstream out;
    out << std::uppercase << std::hex;
    for (unsigned char c : value) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~') {
            out << static_cast<char>(c);
        } else {
            out << '%' << std::setw(2) << std::setfill('0')
                << static_cast<int>(c);
        }
    }
    return out.str();
}

std::string decodeField(const std::string& value) {
    std::string result;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            auto hexValue = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                return -1;
            };
            const int hi = hexValue(value[i + 1]);
            const int lo = hexValue(value[i + 2]);
            if (hi >= 0 && lo >= 0) {
                result.push_back(static_cast<char>(hi * 16 + lo));
                i += 2;
                continue;
            }
        }
        result.push_back(value[i]);
    }
    return result;
}

std::vector<std::string> splitRaw(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == delimiter) {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    fields.push_back(current);
    return fields;
}

std::string pack(const std::string& command, const std::vector<std::string>& args) {
    std::string result = command;
    for (const auto& arg : args) {
        result.push_back('|');
        result += encodeField(arg);
    }
    result.push_back('\n');
    return result;
}

bool unpack(const std::string& line, ProtocolMessage& out) {
    // Accept both a raw protocol line and a complete line ending. The socket
    // receiver normally removes CR/LF, while tests and file readers may not.
    std::string normalized = line;
    while (!normalized.empty() &&
           (normalized.back() == '\n' || normalized.back() == '\r')) {
        normalized.pop_back();
    }
    const auto fields = splitRaw(normalized, '|');
    if (fields.empty() || fields.front().empty()) return false;
    out.command = fields.front();
    out.args.clear();
    for (std::size_t i = 1; i < fields.size(); ++i) {
        out.args.push_back(decodeField(fields[i]));
    }
    return true;
}
}
