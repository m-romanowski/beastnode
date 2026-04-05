#include "main/server/beastnodeserver.h"
#include "ssl_test_support.h"
#include "test_port_support.h"

#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
    namespace beast = boost::beast;
    namespace http = beast::http;
    namespace websocket = beast::websocket;
    namespace net = boost::asio;
    using tcp = net::ip::tcp;

    void require(bool condition, const std::string& message) {
        if (!condition) {
            std::cerr << message << std::endl;
            std::exit(1);
        }
    }

    class ScopedServer
    {
    public:
        explicit ScopedServer(const std::function<void(beastnode::EventHandler&)>& configure)
            : mPort(beastnode::test::acquireEphemeralPort()),
              mServer("127.0.0.1", mPort) {
#if BEASTNODE_ENABLE_SSL
            mServer.loadCertificates(mCertificates.certificatePath(), mCertificates.privateKeyPath());
#endif
            auto* handler = mServer.eventHandler();
            handler->reset();
            configure(*handler);

            mThread = std::thread([this] {
                mServer.run();
            });

            waitUntilListening(mPort);
        }

        ~ScopedServer() {
            mServer.stop();

            if (mThread.joinable()) {
                mThread.join();
            }

            mServer.eventHandler()->reset();
        }

        unsigned short port() const {
            return mPort;
        }

    private:
        static void waitUntilListening(unsigned short port) {
            net::io_context ioContext;
            tcp::resolver resolver(ioContext);
            auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));

            for(int attempt = 0; attempt < 100; ++attempt) {
                beast::tcp_stream stream(ioContext);
                beast::error_code errorCode;

                stream.connect(endpoints, errorCode);
                if (!errorCode) {
                    stream.socket().shutdown(tcp::socket::shutdown_both, errorCode);
                    return;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }

            require(false, "Server did not start listening in time.");
        }

        unsigned short mPort;
        beastnode::BeastNodeServer mServer;
#if BEASTNODE_ENABLE_SSL
        beastnode::test::ScopedTestCertificates mCertificates;
#endif
        std::thread mThread;
    };

    http::response<http::string_body> performHttpGet(unsigned short port, const std::string& target) {
        net::io_context ioContext;
        tcp::resolver resolver(ioContext);
        beast::tcp_stream stream(ioContext);

        auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));
        stream.connect(endpoints);

        http::request<http::string_body> request{ http::verb::get, target, 11 };
        request.set(http::field::host, "127.0.0.1");
        request.set(http::field::user_agent, "beastnode-test");

        http::write(stream, request);

        beast::flat_buffer buffer;
        http::response<http::string_body> response;
        http::read(stream, buffer, response);

        beast::error_code errorCode;
        stream.socket().shutdown(tcp::socket::shutdown_both, errorCode);

        return response;
    }

    http::response<http::string_body> performHttpRequest(
        unsigned short port,
        http::verb method,
        const std::string& target,
        const std::string& body = "",
        const std::vector<std::pair<std::string, std::string>>& headers = {}
    ) {
        net::io_context ioContext;
        tcp::resolver resolver(ioContext);
        beast::tcp_stream stream(ioContext);

        auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));
        stream.connect(endpoints);

        http::request<http::string_body> request{ method, target, 11 };
        request.set(http::field::host, "127.0.0.1");
        request.set(http::field::user_agent, "beastnode-test");
        for (const auto& [name, value] : headers) {
            request.set(name, value);
        }
        request.body() = body;
        request.prepare_payload();

        http::write(stream, request);

        beast::flat_buffer buffer;
        http::response<http::string_body> response;
        http::read(stream, buffer, response);

        beast::error_code errorCode;
        stream.socket().shutdown(tcp::socket::shutdown_both, errorCode);

        return response;
    }

    std::string performWebSocketRoundTrip(unsigned short port, const std::string& target, const std::string& message) {
        net::io_context ioContext;
        tcp::resolver resolver(ioContext);
        websocket::stream<tcp::socket> ws(ioContext);

        auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));
        auto endpoint = net::connect(ws.next_layer(), endpoints);
        ws.handshake("127.0.0.1:" + std::to_string(endpoint.port()), target);

        ws.write(net::buffer(message));

        beast::flat_buffer buffer;
        ws.read(buffer);
        ws.close(websocket::close_code::normal);

        return beast::buffers_to_string(buffer.data());
    }

    beastnode::qbytearray_t performBinaryWebSocketRoundTrip(
        unsigned short port,
        const std::string& target,
        const beastnode::qbytearray_t& message
    ) {
        net::io_context ioContext;
        tcp::resolver resolver(ioContext);
        websocket::stream<tcp::socket> ws(ioContext);

        auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));
        auto endpoint = net::connect(ws.next_layer(), endpoints);
        ws.handshake("127.0.0.1:" + std::to_string(endpoint.port()), target);

        ws.binary(true);
        ws.write(net::buffer(message));

        beast::flat_buffer buffer;
        ws.read(buffer);
        require(ws.got_binary(), "Expected binary WebSocket response frame.");
        ws.close(websocket::close_code::normal);

        const auto responseText = beast::buffers_to_string(buffer.data());
        return beastnode::qbytearray_t(responseText.begin(), responseText.end());
    }

    void sendWebSocketPing(unsigned short port, const std::string& target, const std::string& payload) {
        net::io_context ioContext;
        tcp::resolver resolver(ioContext);
        websocket::stream<tcp::socket> ws(ioContext);

        auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));
        auto endpoint = net::connect(ws.next_layer(), endpoints);
        ws.handshake("127.0.0.1:" + std::to_string(endpoint.port()), target);
        ws.ping(websocket::ping_data{ payload });
        ws.close(websocket::close_code::normal);
    }

    void testDefaultHttpFallback() {
        ScopedServer server([](beastnode::EventHandler&) {});

        const auto response = performHttpGet(server.port(), "/");

        require(
            response.result() == http::status::not_implemented,
            "Expected 501 response when no HTTP handler is configured."
        );
        require(
            response.body() == "No HTTP request handler configured.",
            "Expected fallback HTTP body to describe the missing handler."
        );
    }

    void testHttpAndWebSocketRoundTrip() {
        ScopedServer server([](beastnode::EventHandler& handler) {
            handler.onHttpRequest = [](auto request, auto response, auto send) {
                if (request->target() == "/health") {
                    response->makeJSONMessageResponse("{\"ok\":true}");
                } else if (request->target() == "/echo" && request->methodAsString() == "POST") {
                    response->makeJSONMessageResponse(
                        std::string("{\"body\":\"") + request->body() + "\"}"
                    );
                } else if (request->target() == "/patch" && request->methodAsString() == "PATCH") {
                    response->makeJSONMessageResponse(
                        std::string("{\"method\":\"") + request->methodAsString() +
                        "\",\"body\":\"" + request->body() + "\"}"
                    );
                } else if (request->target() == "/ws" && request->isUpgrade()) {
                    response->makeWebSocketUpgrade();
                } else {
                    response->makeNotFoundResponse(request->target());
                }

                send();
            };

            handler.onTextMessage.connect([](auto&, auto request, auto response) {
                *response = "echo:" + *request;
            });
        });

        const auto httpResponse = performHttpGet(server.port(), "/health");
        require(httpResponse.result() == http::status::ok, "Expected /health to return 200 OK.");
        require(httpResponse.body() == "{\"ok\":true}", "Expected /health to return the configured JSON payload.");

        const auto postResponse = performHttpRequest(
            server.port(),
            http::verb::post,
            "/echo",
            "{\"hello\":\"world\"}"
        );
        require(postResponse.result() == http::status::ok, "Expected POST /echo to return 200 OK.");
        require(
            postResponse.body() == "{\"body\":\"{\"hello\":\"world\"}\"}",
            std::string("Expected POST /echo handler to observe the request body. Actual body: ") + postResponse.body()
        );

        const auto patchResponse = performHttpRequest(
            server.port(),
            http::verb::patch,
            "/patch",
            "{\"name\":\"updated\"}"
        );
        require(patchResponse.result() == http::status::ok, "Expected PATCH /patch to return 200 OK.");
        require(
            patchResponse.body() == "{\"method\":\"PATCH\",\"body\":\"{\"name\":\"updated\"}\"}",
            std::string("Expected PATCH /patch handler to observe the request body. Actual body: ") +
                patchResponse.body()
        );

        const auto wsResponse = performWebSocketRoundTrip(server.port(), "/ws", "hello");
        require(wsResponse == "echo:hello", "Expected WebSocket round-trip echo response.");
    }

    void testPingPayloadPreserved() {
        std::mutex mutex;
        std::condition_variable condition;
        std::string receivedPayload;
        bool received = false;

        ScopedServer server([&](beastnode::EventHandler& handler) {
            handler.onHttpRequest = [](auto request, auto response, auto send) {
                if (request->target() == "/ws" && request->isUpgrade()) {
                    response->makeWebSocketUpgrade();
                } else {
                    response->makeNotFoundResponse(request->target());
                }

                send();
            };

            handler.onPing.connect([&](auto&, auto payload) {
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    receivedPayload = *payload;
                    received = true;
                }
                condition.notify_one();
            });
        });

        const std::string payload("ab\0cd", 5);
        sendWebSocketPing(server.port(), "/ws", payload);

        std::unique_lock<std::mutex> lock(mutex);
        const bool notified = condition.wait_for(lock, std::chrono::seconds(2), [&] {
            return received;
        });

        require(notified, "Expected ping callback to be triggered.");
        require(receivedPayload.size() == payload.size(), "Expected ping payload size to be preserved.");
        require(receivedPayload == payload, "Expected ping payload bytes to be preserved exactly.");
    }

    void testBinaryWebSocketRoundTrip() {
        beastnode::qbytearray_t receivedRequest;
        ScopedServer server([&](beastnode::EventHandler& handler) {
            handler.onHttpRequest = [](auto request, auto response, auto send) {
                if (request->target() == "/ws" && request->isUpgrade()) {
                    response->makeWebSocketUpgrade();
                } else {
                    response->makeNotFoundResponse(request->target());
                }

                send();
            };

            handler.onBinaryMessage.connect([&](auto&, auto request, auto response) {
                receivedRequest = *request;
                response->assign(request->rbegin(), request->rend());
            });
        });

        const beastnode::qbytearray_t payload{ 0x00, 0x01, 0x7f, 0x80, 0xff };
        const auto response = performBinaryWebSocketRoundTrip(server.port(), "/ws", payload);
        const beastnode::qbytearray_t expectedResponse{ 0xff, 0x80, 0x7f, 0x01, 0x00 };

        require(receivedRequest == payload, "Expected binary request payload bytes to be preserved exactly.");
        require(response == expectedResponse, "Expected binary response payload bytes to match the configured reply.");
    }

    void testServerHandlersAreIsolatedPerInstance() {
        ScopedServer firstServer([](beastnode::EventHandler& handler) {
            handler.onHttpRequest = [](auto request, auto response, auto send) {
                if (request->target() == "/identity") {
                    response->makeJSONMessageResponse("{\"server\":\"first\"}");
                } else if (request->target() == "/ws" && request->isUpgrade()) {
                    response->makeWebSocketUpgrade();
                } else {
                    response->makeNotFoundResponse(request->target());
                }

                send();
            };

            handler.onTextMessage.connect([](auto&, auto request, auto response) {
                *response = "first:" + *request;
            });
        });

        ScopedServer secondServer([](beastnode::EventHandler& handler) {
            handler.onHttpRequest = [](auto request, auto response, auto send) {
                if (request->target() == "/identity") {
                    response->makeJSONMessageResponse("{\"server\":\"second\"}");
                } else if (request->target() == "/ws" && request->isUpgrade()) {
                    response->makeWebSocketUpgrade();
                } else {
                    response->makeNotFoundResponse(request->target());
                }

                send();
            };

            handler.onTextMessage.connect([](auto&, auto request, auto response) {
                *response = "second:" + *request;
            });
        });

        const auto firstHttp = performHttpGet(firstServer.port(), "/identity");
        const auto secondHttp = performHttpGet(secondServer.port(), "/identity");

        require(firstHttp.body() == "{\"server\":\"first\"}", "Expected first server HTTP handler to stay isolated.");
        require(
            secondHttp.body() == "{\"server\":\"second\"}",
            "Expected second server HTTP handler to stay isolated."
        );

        const auto firstWs = performWebSocketRoundTrip(firstServer.port(), "/ws", "hello");
        const auto secondWs = performWebSocketRoundTrip(secondServer.port(), "/ws", "hello");

        require(firstWs == "first:hello", "Expected first server WebSocket handler to stay isolated.");
        require(secondWs == "second:hello", "Expected second server WebSocket handler to stay isolated.");
    }
}

int main() {
    testDefaultHttpFallback();
    testHttpAndWebSocketRoundTrip();
    testPingPayloadPreserved();
    testBinaryWebSocketRoundTrip();
    testServerHandlersAreIsolatedPerInstance();
    return 0;
}
