#include "chat/net.hpp"
#include "chat/server.hpp"
#include <cstdlib>
#include <iostream>

int main(int argc, char* argv[]) {
    chat::SocketRuntime runtime;
    unsigned long port = 54000;
    std::string directory = "data";
    if (argc >= 2) {
        try { port = std::stoul(argv[1]); }
        catch (...) { std::cerr << "Invalid port\n"; return 1; }
    }
    if (argc >= 3) directory = argv[2];
    if (port == 0 || port > 65535) {
        std::cerr << "Port must be between 1 and 65535\n";
        return 1;
    }
    chat::ChatServer server(static_cast<std::uint16_t>(port), directory);
    return server.run() ? 0 : 1;
}
