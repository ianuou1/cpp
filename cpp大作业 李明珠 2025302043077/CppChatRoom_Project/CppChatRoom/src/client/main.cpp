#include "chat/client.hpp"
#include "chat/net.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    chat::SocketRuntime runtime;
    std::string host = "127.0.0.1";
    unsigned long port = 54000;
    if (argc >= 2) host = argv[1];
    if (argc >= 3) {
        try { port = std::stoul(argv[2]); }
        catch (...) { std::cerr << "Invalid port\n"; return 1; }
    }
    if (port == 0 || port > 65535) {
        std::cerr << "Port must be between 1 and 65535\n";
        return 1;
    }
    chat::ChatClient client(host, static_cast<std::uint16_t>(port));
    if (!client.connect()) return 1;
    client.runConsole();
    return 0;
}
