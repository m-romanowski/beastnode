#include "main/common/httprequest.h"
#include "main/common/httprequestheader.h"
#include "main/common/httpresponse.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
    void require(bool condition, const std::string& message) {
        if (!condition) {
            std::cerr << message << std::endl;
            std::exit(1);
        }
    }
}

int main() {
    beastnode::HttpRequestHeader header;
    require(
        header.httpRequestFromString("GET") == beastnode::HttpRequestMethod::GET,
        "Expected GET to map to HttpRequestMethod::GET."
    );
    require(
        header.httpRequestFromString("HEAD") == beastnode::HttpRequestMethod::HEAD,
        "Expected HEAD to map to HttpRequestMethod::HEAD."
    );
    require(
        header.httpRequestFromString("POST") == beastnode::HttpRequestMethod::POST,
        "Expected POST to map to HttpRequestMethod::POST."
    );
    require(
        header.httpRequestFromString("PUT") == beastnode::HttpRequestMethod::PUT,
        "Expected PUT to map to HttpRequestMethod::PUT."
    );
    require(
        header.httpRequestFromString("DELETE") == beastnode::HttpRequestMethod::DELETE,
        "Expected DELETE to map to HttpRequestMethod::DELETE."
    );
    require(
        header.httpRequestFromString("CONNECT") == beastnode::HttpRequestMethod::CONNECT,
        "Expected CONNECT to map to HttpRequestMethod::CONNECT."
    );
    require(
        header.httpRequestFromString("OPTIONS") == beastnode::HttpRequestMethod::OPTIONS,
        "Expected OPTIONS to map to HttpRequestMethod::OPTIONS."
    );
    require(
        header.httpRequestFromString("TRACE") == beastnode::HttpRequestMethod::TRACE,
        "Expected TRACE to map to HttpRequestMethod::TRACE."
    );
    require(
        header.httpRequestFromString("PATCH") == beastnode::HttpRequestMethod::PATCH,
        "Expected PATCH to map to HttpRequestMethod::PATCH."
    );
    require(
        header.httpRequestFromString("UNKNOWN") == beastnode::HttpRequestMethod::UNDEFINED,
        "Expected unknown methods to map to HttpRequestMethod::UNDEFINED."
    );

    auto request = std::make_shared<beastnode::HttpRequest>();
    request->addHeaderItem("Version", 11u);
    request->addHeaderItem("KeepAlive", true);
    request->addHeaderItem("Upgrade", false);

    beastnode::HttpResponse response(request);

    require(!response.shouldMakeWebSocketSessionUpgrade(), "Expected WebSocket upgrade to be disabled by default.");

    response.makeNotImplementedResponse("No HTTP request handler configured.");
    const auto dispatched = response.dispatch();

    require(dispatched.result() == boost::beast::http::status::not_implemented,
        "Expected 501 Not Implemented response status.");
    require(dispatched.body() == "No HTTP request handler configured.",
        "Expected not-implemented response body to match the fallback message.");
    require(dispatched.keep_alive(), "Expected fallback response to preserve keep-alive.");

    return 0;
}
