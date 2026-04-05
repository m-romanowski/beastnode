#include "beastnode.h"

#include <iostream>
#include <string>

namespace
{
    void printUsage(const char* executable) {
        std::cerr
            << "Usage: " << executable << " <certificate-chain.pem> [host] [port] [target] [message]\n"
            << "Example: " << executable << " certs/localhost-cert.pem 127.0.0.1 9443 /node/test_room hello\n";
    }
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 6) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string certificatePath = argv[1];
    const std::string host = argc >= 3 ? argv[2] : "127.0.0.1";
    const unsigned short port = argc >= 4
        ? static_cast<unsigned short>(std::stoi(argv[3]))
        : 9443;
    const std::string target = argc >= 5 ? argv[4] : "/node/test_room";
    const std::string message = argc == 6 ? argv[5] : "hello";

    beastnode::BeastNodeHttpClient httpClient(host, port);
    httpClient.enableSsl();
    httpClient.loadCaCertificates(certificatePath);

    const auto httpResponse = httpClient.get("/health");
    std::cout << "HTTPS status: " << httpResponse.status << '\n';
    std::cout << "HTTPS body: " << httpResponse.body << '\n';

    beastnode::BeastNodeWebSocketClient wsClient(host, port);
    wsClient.enableSsl();
    wsClient.loadCaCertificates(certificatePath);
    wsClient.connect(target);
    wsClient.send(message);

    std::cout << "WSS reply: " << wsClient.receive() << std::endl;

    wsClient.close();
    return 0;
}
