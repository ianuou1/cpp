#include "chat/client.hpp"
#include "chat/protocol.hpp"
#include "chat/util.hpp"
#include <iostream>
#include <sstream>

namespace chat {
ChatClient::ChatClient(std::string host, std::uint16_t port)
    : host_(std::move(host)), port_(port) {}
ChatClient::~ChatClient() { disconnect(); }

bool ChatClient::connect() {
    socket_ = connectTo(host_, port_);
    if (socket_ == invalid_socket_value) {
        std::cerr << "Unable to connect to " << host_ << ":" << port_ << "\n";
        return false;
    }
    connected_ = true;
    receiver_ = std::thread(&ChatClient::receiveLoop, this);
    return true;
}

void ChatClient::disconnect() {
    if (!connected_.exchange(false)) return;
    if (socket_ != invalid_socket_value) {
        sendLine(socket_, pack("QUIT"), &writeMutex_);
        closeSocket(socket_);
        socket_ = invalid_socket_value;
    }
    if (receiver_.joinable() && receiver_.get_id() != std::this_thread::get_id()) {
        receiver_.join();
    }
}

void ChatClient::receiveLoop() {
    std::string line;
    while (connected_ && receiveLine(socket_, line)) {
        ProtocolMessage message;
        if (!unpack(line, message)) continue;
        const auto get = [&](std::size_t i) -> std::string {
            return i < message.args.size() ? message.args[i] : "";
        };
        if (message.command == "INFO") {
            std::cout << "\n[INFO] " << get(0) << "\n> " << std::flush;
        } else if (message.command == "ERROR") {
            std::cout << "\n[ERROR] " << get(0) << "\n> " << std::flush;
        } else if (message.command == "OK") {
            std::cout << "\n[OK] " << get(0) << "\n> " << std::flush;
        } else if (message.command == "LOGIN_OK") {
            std::cout << "\nLogged in as " << get(0) << " (" << get(1) << ")\n> " << std::flush;
        } else if (message.command == "NOTICE") {
            std::cout << "\n[NOTICE] " << get(0) << "\n> " << std::flush;
        } else if (message.command == "GROUP_MSG") {
            std::cout << "\n[" << get(0) << "] [GROUP] " << get(1)
                      << ": " << get(2) << "\n> " << std::flush;
        } else if (message.command == "PRIVATE_MSG") {
            std::cout << "\n[" << get(0) << "] [PRIVATE from " << get(1)
                      << "] " << get(2) << "\n> " << std::flush;
        } else if (message.command == "PRIVATE_SENT") {
            std::cout << "\n[" << get(0) << "] [PRIVATE to " << get(1)
                      << "] " << get(2) << "\n> " << std::flush;
        } else if (message.command == "ONLINE_LIST") {
            std::cout << "\nOnline users (" << get(0) << "): " << get(1) << "\n> " << std::flush;
        } else if (message.command == "HISTORY_BEGIN") {
            std::cout << "\n----- history: " << get(0) << " record(s) -----\n";
        } else if (message.command == "HISTORY_ITEM") {
            std::cout << get(0) << " [" << get(1) << "] " << get(2)
                      << " -> " << get(3) << " : " << get(4) << "\n";
        } else if (message.command == "HISTORY_END") {
            std::cout << "----- end of history -----\n> " << std::flush;
        } else if (message.command == "HELP_TEXT") {
            std::cout << "\n" << get(0) << "\n> " << std::flush;
        } else if (message.command == "BYE") {
            std::cout << "\n" << get(0) << "\n";
        }
    }
    connected_ = false;
}

bool ChatClient::sendCommand(const std::string& command,
                             const std::vector<std::string>& args) {
    if (!connected_) return false;
    return sendLine(socket_, pack(command, args), &writeMutex_);
}

void ChatClient::printHelp() const {
    std::cout
        << "\nCommands:\n"
        << "  register <username> <password>\n"
        << "  login <username> <password>\n"
        << "  group <message>\n"
        << "  pm <username> <message>\n"
        << "  online                         (admin only)\n"
        << "  history [all|group|private] [peer] [limit]\n"
        << "  clear [all|group|private] [peer]\n"
        << "  help\n"
        << "  quit\n\n";
}

void ChatClient::processInput(const std::string& input) {
    const std::string line = trim(input);
    if (line.empty()) return;
    std::istringstream stream(line);
    std::string command;
    stream >> command;
    command = lower(command);
    if (command == "register" || command == "login") {
        std::string username, password;
        stream >> username >> password;
        if (username.empty() || password.empty()) {
            std::cout << "Usage: " << command << " <username> <password>\n";
            return;
        }
        sendCommand(command == "register" ? "REGISTER" : "LOGIN", {username, password});
    } else if (command == "group") {
        std::string content;
        std::getline(stream, content);
        content = trim(content);
        sendCommand("GROUP", {content});
    } else if (command == "pm") {
        std::string target;
        stream >> target;
        std::string content;
        std::getline(stream, content);
        content = trim(content);
        if (target.empty() || content.empty()) {
            std::cout << "Usage: pm <username> <message>\n";
            return;
        }
        sendCommand("PRIVATE", {target, content});
    } else if (command == "online") {
        sendCommand("ONLINE");
    } else if (command == "history") {
        std::string scope = "all", peer, limit = "50";
        stream >> scope >> peer >> limit;
        sendCommand("HISTORY", {scope, peer, limit});
    } else if (command == "clear") {
        std::string scope = "all", peer;
        stream >> scope >> peer;
        std::cout << "Delete selected history? Type YES to confirm: ";
        std::string confirm;
        std::getline(std::cin, confirm);
        if (confirm == "YES") sendCommand("CLEAR_HISTORY", {scope, peer});
        else std::cout << "Cancelled.\n";
    } else if (command == "help") {
        printHelp();
        sendCommand("HELP");
    } else if (command == "quit" || command == "exit") {
        disconnect();
    } else {
        std::cout << "Unknown command. Type help.\n";
    }
}

void ChatClient::runConsole() {
    printHelp();
    std::string line;
    while (connected_) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        processInput(line);
    }
    disconnect();
}
}
