#include "util/macroutil.h"
#include "main/server/beastnodeserver.h"

#include <iostream>
#include <regex>
#include <string>

namespace
{
    void printUsage(const char* executable) {
        std::cerr
            << "Usage: " << executable << " <certificate-chain.pem> <private-key.pem> [dh-params.pem]\n"
            << "Example: " << executable
            << " certs/localhost-cert.pem certs/localhost-key.pem certs/localhost-dh.pem\n";
    }
}

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string certificateChainPath = argv[1];
    const std::string privateKeyPath = argv[2];
    const std::string tmpDhPath = argc == 4 ? argv[3] : "";

    beastnode::BeastNodeServer server("127.0.0.1", 9443);
    auto* eventHandler = server.eventHandler();

    if (tmpDhPath.empty()) {
        server.loadCertificates(certificateChainPath, privateKeyPath);
    } else {
        server.loadCertificates(certificateChainPath, privateKeyPath, tmpDhPath);
    }

    eventHandler->onAccept.connect([](auto& _session, auto _response) {
        UNUSED(_session);
        UNUSED(_response);
        std::cout << "SSL connection accepted" << std::endl;
    });

    eventHandler->onTextMessage.connect([](auto& _session, auto _request, auto _response) {
        UNUSED(_session);

        std::cout << *_request.get() << std::endl;
        *_response = "Secure response " + *_request.get();
    });

    eventHandler->onClose.connect([](auto& _session) {
        UNUSED(_session);
        std::cout << "SSL connection closed" << std::endl;
    });

    eventHandler->onHttpRequest = [&](auto _request, auto _response, auto _send) {
        std::cout << "Target: " << _request->target() << std::endl;
        std::cout << "Method: " << _request->methodAsString() << std::endl;
        std::cout << "Version: " << _request->version() << std::endl;
        std::cout << "KeepAlive: " << _request->keepAlive() << std::endl;
        std::cout << "IsUpgrade: " << _request->isUpgrade() << std::endl;

        std::regex regex("^/node/[a-zA-Z]+_[a-zA-Z]+$");
        if (_request->target() == "/health") {
            _response->makeJSONMessageResponse("{\"secure\":true}");
        } else if (std::regex_match(_request->target(), regex) && _request->isUpgrade()) {
            _response->makeWebSocketUpgrade();
        } else {
            _response->makeBadRequestResponse("404 Bad request");
        }

        _send();
    };

    server.run();

    return 0;
}
