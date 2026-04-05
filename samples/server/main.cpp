#include "util/macroutil.h"
#include "main/server/beastnodeserver.h"

#include <any>
#include <iostream>
#include <regex>
#include <string>

namespace
{
    const std::string kBasicAuthRoute = "/auth/basic";
    const std::string kExpectedAuthorization = "Basic " + std::string("dXNlcjpwYXNzd29yZA==");

    bool hasExpectedBasicAuth(const beastnode::request_ptr_t& request) {
        try {
            const auto authorization = std::any_cast<std::string>(request->headerValueByKey("Authorization"));
            return authorization == kExpectedAuthorization;
        } catch (const std::bad_any_cast&) {
            return false;
        } catch (const std::invalid_argument&) {
            return false;
        }
    }
}

int main() {
    beastnode::BeastNodeServer server("127.0.0.1", 9000);
    auto* eventHandler = server.eventHandler();

    eventHandler->onAccept.connect([](auto& _session, auto _response) {
        UNUSED(_session);
        UNUSED(_response);
        std::cout << "Connection accepted" << std::endl;
    });

    eventHandler->onTextMessage.connect([](auto& _session, auto _request, auto _response) {
        UNUSED(_session);

        std::cout << *_request.get() << std::endl;
        *_response = "Response " + *_request.get();
    });

    eventHandler->onClose.connect([](auto& _session) {
        UNUSED(_session);
        std::cout << "Connection closed" << std::endl;
    });

    eventHandler->onHttpRequest = [&](auto _request, auto _response, auto _send) {
        std::cout << "Target: " << _request->target() << std::endl;
        std::cout << "Method: " << _request->methodAsString() << std::endl;
        std::cout << "Version: " << _request->version() << std::endl;
        std::cout << "KeepAlive: " << _request->keepAlive() << std::endl;
        std::cout << "IsUpgrade: " << _request->isUpgrade() << std::endl;

        std::regex regex("^/node/[a-zA-Z]+_[a-zA-Z]+$");
        if (_request->target() == kBasicAuthRoute) {
            if (hasExpectedBasicAuth(_request)) {
                _response->makeJSONMessageResponse("{\"authenticated\":true,\"user\":\"user\"}");
            } else {
                _response->makeUnauthorizedResponse("Missing or invalid Basic authorization header.");
            }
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
