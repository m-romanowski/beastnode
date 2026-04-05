#include "beastnode.h"
#include "ssl_test_support.h"
#include "test_port_support.h"

#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <thread>

namespace
{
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
            namespace net = boost::asio;
            using tcp = net::ip::tcp;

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

            require(false, "WebSocket test server did not start listening in time.");
        }

        unsigned short mPort;
        beastnode::BeastNodeServer mServer;
#if BEASTNODE_ENABLE_SSL
        beastnode::test::ScopedTestCertificates mCertificates;
#endif
        std::thread mThread;
    };
}

int main() {
    ScopedServer server([](beastnode::EventHandler& handler) {
        handler.onHttpRequest = [](auto request, auto response, auto send) {
            if (request->target() == "/ws" && request->isUpgrade()) {
                response->makeWebSocketUpgrade();
            } else {
                response->makeNotFoundResponse(request->target());
            }

            send();
        };

        handler.onTextMessage.connect([](auto&, auto request, auto response) {
            *response = "echo:" + *request;
        });

        handler.onBinaryMessage.connect([](auto&, auto request, auto response) {
            response->assign(request->rbegin(), request->rend());
        });
    });

    beastnode::BeastNodeWebSocketClient client("127.0.0.1", server.port());

    require(client.host() == "127.0.0.1", "Expected WebSocket client host accessor to return the configured host.");
    require(client.port() == server.port(), "Expected WebSocket client port accessor to return the configured port.");
    require(
        client.url() == "127.0.0.1:" + std::to_string(server.port()),
        "Expected WebSocket client url accessor to return host:port."
    );
    require(!client.ssl(), "Expected first-cut WebSocket client to report SSL disabled.");
    require(!client.connected(), "Expected WebSocket client to start disconnected.");

    client.connect("/ws");
    require(client.connected(), "Expected WebSocket client to report connected after handshake.");

    client.send("hello");
    require(client.receive() == "echo:hello", "Expected WebSocket client round-trip echo response.");

    const beastnode::qbytearray_t binaryRequest{ 0x00, 0x01, 0x7f, 0x80, 0xff };
    const beastnode::qbytearray_t expectedBinaryResponse{ 0xff, 0x80, 0x7f, 0x01, 0x00 };
    client.send(binaryRequest);
    require(client.receiveBinary() == expectedBinaryResponse, "Expected WebSocket client binary round-trip response.");

    client.close();
    require(!client.connected(), "Expected WebSocket client to report disconnected after close.");

    {
        auto scopedConnection = client.scopedConnect("/ws");
        require(client.connected(), "Expected scopedConnect to establish the WebSocket connection.");
        client.send("scoped");
        require(client.receive() == "echo:scoped", "Expected scoped connection round-trip echo response.");
        static_cast<void>(scopedConnection);
    }

    require(!client.connected(), "Expected scoped connection to auto-close on scope exit.");

    return 0;
}
