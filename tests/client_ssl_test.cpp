#include "beastnode.h"
#include "ssl_test_support.h"
#include "test_port_support.h"

#include <boost/asio.hpp>

#include <chrono>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <thread>

namespace
{
    namespace net = boost::asio;
    using tcp = net::ip::tcp;

    void require(bool condition, const std::string& message) {
        if (!condition) {
            std::cerr << message << std::endl;
            std::exit(1);
        }
    }

    class ScopedSslServer
    {
    public:
        explicit ScopedSslServer(const std::function<void(beastnode::EventHandler&)>& configure)
            : mPort(beastnode::test::acquireEphemeralPort()),
              mServer("127.0.0.1", mPort),
              mCertificates() {
            mServer.loadCertificates(mCertificates.certificatePath(), mCertificates.privateKeyPath());

            auto* handler = mServer.eventHandler();
            handler->reset();
            configure(*handler);

            mThread = std::thread([this] {
                mServer.run();
            });

            waitUntilListening(mPort);
        }

        ~ScopedSslServer() {
            mServer.stop();

            if (mThread.joinable()) {
                mThread.join();
            }

            mServer.eventHandler()->reset();
        }

        const beastnode::test::ScopedTestCertificates& certificates() const {
            return mCertificates;
        }

        unsigned short port() const {
            return mPort;
        }

    private:
        static void waitUntilListening(unsigned short port) {
            net::io_context ioContext;
            tcp::resolver resolver(ioContext);
            auto endpoints = resolver.resolve("127.0.0.1", std::to_string(port));

            for (int attempt = 0; attempt < 100; ++attempt) {
                tcp::socket socket(ioContext);
                boost::system::error_code errorCode;

                socket.connect(*endpoints.begin(), errorCode);
                if (!errorCode) {
                    socket.shutdown(tcp::socket::shutdown_both, errorCode);
                    return;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }

            require(false, "SSL test server did not start listening in time.");
        }

        unsigned short mPort;
        beastnode::BeastNodeServer mServer;
        beastnode::test::ScopedTestCertificates mCertificates;
        std::thread mThread;
    };
}

int main() {
    ScopedSslServer server([](beastnode::EventHandler& handler) {
        handler.onHttpRequest = [](auto request, auto response, auto send) {
            if (request->target() == "/health") {
            response->makeJSONMessageResponse("{\"secure\":true}");
            } else if (request->target() == "/ws" && request->isUpgrade()) {
                response->makeWebSocketUpgrade();
            } else {
                response->makeNotFoundResponse(request->target());
            }

            send();
        };

        handler.onTextMessage.connect([](auto&, auto request, auto response) {
            *response = "secure:" + *request;
        });

        handler.onBinaryMessage.connect([](auto&, auto request, auto response) {
            response->assign(request->rbegin(), request->rend());
        });
    });

    beastnode::BeastNodeHttpClient httpClient("localhost", server.port());
    httpClient.enableSsl();
    httpClient.loadCaCertificates(server.certificates().certificatePath());

    require(httpClient.ssl(), "Expected HTTP client to report SSL enabled after configuration.");
    const auto httpResponse = httpClient.get("/health");
    require(httpResponse.status == 200, "Expected HTTPS client GET /health to return 200.");
    require(
        httpResponse.body == "{\"secure\":true}",
        "Expected HTTPS client GET /health to return the configured JSON payload."
    );

    beastnode::BeastNodeWebSocketClient wsClient("localhost", server.port());
    wsClient.enableSsl();
    wsClient.loadCaCertificates(server.certificates().certificatePath());

    require(wsClient.ssl(), "Expected WebSocket client to report SSL enabled after configuration.");
    wsClient.connect("/ws");
    require(wsClient.connected(), "Expected secure WebSocket client to report connected after handshake.");

    wsClient.send("hello");
    require(wsClient.receive() == "secure:hello", "Expected secure WebSocket text round-trip echo response.");

    const beastnode::qbytearray_t binaryRequest{ 0x10, 0x20, 0x30, 0x40 };
    const beastnode::qbytearray_t expectedBinaryResponse{ 0x40, 0x30, 0x20, 0x10 };
    wsClient.send(binaryRequest);
    require(
        wsClient.receiveBinary() == expectedBinaryResponse,
        "Expected secure WebSocket binary round-trip response."
    );

    wsClient.close();
    require(!wsClient.connected(), "Expected secure WebSocket client to report disconnected after close.");

    bool wrongHostHttpFailed = false;
    try {
        beastnode::BeastNodeHttpClient wrongHostHttpClient("127.0.0.1", server.port());
        wrongHostHttpClient.enableSsl();
        wrongHostHttpClient.loadCaCertificates(server.certificates().certificatePath());
        static_cast<void>(wrongHostHttpClient.get("/health"));
    } catch (const std::exception&) {
        wrongHostHttpFailed = true;
    }
    require(wrongHostHttpFailed, "Expected HTTPS client hostname verification to reject a host mismatch.");

    bool wrongHostWsFailed = false;
    try {
        beastnode::BeastNodeWebSocketClient wrongHostWsClient("127.0.0.1", server.port());
        wrongHostWsClient.enableSsl();
        wrongHostWsClient.loadCaCertificates(server.certificates().certificatePath());
        wrongHostWsClient.connect("/ws");
    } catch (const std::exception&) {
        wrongHostWsFailed = true;
    }
    require(wrongHostWsFailed, "Expected WSS client hostname verification to reject a host mismatch.");

    beastnode::BeastNodeHttpClient relaxedHttpClient("127.0.0.1", server.port());
    relaxedHttpClient.enableSsl();
    relaxedHttpClient.setVerifyPeer(false);
    const auto relaxedHttpResponse = relaxedHttpClient.get("/health");
    require(
        relaxedHttpResponse.status == 200,
        "Expected HTTPS client with verification disabled to allow a local host mismatch."
    );

    beastnode::BeastNodeWebSocketClient relaxedWsClient("127.0.0.1", server.port());
    relaxedWsClient.enableSsl();
    relaxedWsClient.setVerifyPeer(false);
    relaxedWsClient.connect("/ws");
    relaxedWsClient.send("relaxed");
    require(
        relaxedWsClient.receive() == "secure:relaxed",
        "Expected WSS client with verification disabled to allow a local host mismatch."
    );
    relaxedWsClient.close();

    return 0;
}
