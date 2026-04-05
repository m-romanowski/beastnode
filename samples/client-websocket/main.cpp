#include "beastnode.h"

#include <iostream>
#include <string>

namespace
{
    void printUsage(const char* executable) {
        std::cerr
            << "Usage: " << executable << " [host] [port] [target] [message]\n"
            << "Example: " << executable << " 127.0.0.1 9000 /node/test_room hello\n";
    }
}

int main(int argc, char** argv) {
    if (argc > 5) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string host = argc >= 2 ? argv[1] : "127.0.0.1";
    const unsigned short port = argc >= 3
        ? static_cast<unsigned short>(std::stoi(argv[2]))
        : 9000;
    const std::string target = argc >= 4 ? argv[3] : "/node/test_room";
    const std::string message = argc == 5 ? argv[4] : "hello";

    beastnode::BeastNodeWebSocketClient client(host, port);
    auto connection = client.scopedConnect(target);
    client.send(message);

    std::cout << "Reply: " << client.receive() << std::endl;
    static_cast<void>(connection);
    return 0;
}
