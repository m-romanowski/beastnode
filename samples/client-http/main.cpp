#include "beastnode.h"

#include <iostream>
#include <string>

namespace
{
    void printUsage(const char* executable) {
        std::cerr
            << "Usage: " << executable << " [host] [port]\n"
            << "Example: " << executable << " 127.0.0.1 9000\n";
    }
}

int main(int argc, char** argv) {
    if (argc > 3) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string host = argc >= 2 ? argv[1] : "127.0.0.1";
    const unsigned short port = argc == 3
        ? static_cast<unsigned short>(std::stoi(argv[2]))
        : 9000;

    beastnode::BeastNodeHttpClient client(host, port);
    const auto response = client.get("/auth/basic", {
        { "Authorization", "Basic dXNlcjpwYXNzd29yZA==" }
    });

    std::cout << "Status: " << response.status << '\n';
    for (const auto& [name, value] : response.headers) {
        std::cout << name << ": " << value << '\n';
    }
    std::cout << '\n' << response.body << std::endl;

    return 0;
}
