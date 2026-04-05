#include "beastnode.h"
#include "ssl_test_support.h"
#include "test_port_support.h"

#include <boost/asio.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>

#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <regex>
#include <thread>

namespace
{
    namespace beast = boost::beast;
    namespace http = beast::http;
    namespace websocket = beast::websocket;
    namespace net = boost::asio;
    namespace ssl = boost::asio::ssl;
    using tcp = net::ip::tcp;

    void require(bool condition, const std::string& message) {
        if (!condition) {
            std::cerr << message << std::endl;
            std::exit(1);
        }
    }

    class ScopedSslSampleServer
    {
    public:
        ScopedSslSampleServer()
            : mPort(beastnode::test::acquireEphemeralPort()),
              mServer("127.0.0.1", mPort),
              mCertificates() {
            mServer.loadCertificates(mCertificates.certificatePath(), mCertificates.privateKeyPath());

            auto* handler = mServer.eventHandler();
            handler->reset();

            handler->onTextMessage.connect([](auto&, auto request, auto response) {
                *response = "Secure response " + *request;
            });

            handler->onHttpRequest = [&](auto request, auto response, auto send) {
                std::regex regex("^/node/[a-zA-Z]+_[a-zA-Z]+$");
                if (request->target() == "/health") {
                    response->makeJSONMessageResponse("{\"secure\":true}");
                } else if (std::regex_match(request->target(), regex) && request->isUpgrade()) {
                    response->makeWebSocketUpgrade();
                } else {
                    response->makeBadRequestResponse("404 Bad request");
                }

                send();
            };

            mThread = std::thread([this] {
                mServer.run();
            });

            waitUntilListening(mPort);
        }

        ~ScopedSslSampleServer() {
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

            require(false, "SSL sample server did not start listening in time.");
        }

        unsigned short mPort;
        beastnode::BeastNodeServer mServer;
        beastnode::test::ScopedTestCertificates mCertificates;
        std::thread mThread;
    };

    http::response<http::string_body> performHttpsGet(
        const std::string& host,
        unsigned short port,
        const std::string& target,
        const std::string& caCertificatePath
    ) {
        net::io_context ioContext;
        ssl::context context(ssl::context::tlsv12_client);
        context.load_verify_file(caCertificatePath);

        beast::ssl_stream<beast::tcp_stream> stream(ioContext, context);
        stream.set_verify_mode(ssl::verify_peer);
        stream.set_verify_callback(ssl::host_name_verification(host));

        if (!SSL_set_tlsext_host_name(stream.native_handle(), host.c_str())) {
            throw std::runtime_error("Failed to configure TLS server name indication.");
        }

        tcp::resolver resolver(ioContext);
        auto endpoints = resolver.resolve(host, std::to_string(port));
        beast::get_lowest_layer(stream).connect(endpoints);
        stream.handshake(ssl::stream_base::client);

        http::request<http::empty_body> request{ http::verb::get, target, 11 };
        request.set(http::field::host, host);
        request.set(http::field::user_agent, "beastnode-sample-test");

        http::write(stream, request);

        beast::flat_buffer buffer;
        http::response<http::string_body> response;
        http::read(stream, buffer, response);

        beast::error_code errorCode;
        stream.shutdown(errorCode);

        return response;
    }

    std::string performSecureWebSocketRoundTrip(const std::string& host, unsigned short port, const std::string& target,
        const std::string& message, const std::string& caCertificatePath) {
        net::io_context ioContext;
        ssl::context context(ssl::context::tlsv12_client);
        context.load_verify_file(caCertificatePath);

        websocket::stream<beast::ssl_stream<tcp::socket>> ws(ioContext, context);
        ws.next_layer().set_verify_mode(ssl::verify_peer);
        ws.next_layer().set_verify_callback(ssl::host_name_verification(host));

        if (!SSL_set_tlsext_host_name(ws.next_layer().native_handle(), host.c_str())) {
            throw std::runtime_error("Failed to configure TLS server name indication.");
        }

        tcp::resolver resolver(ioContext);
        auto endpoints = resolver.resolve(host, std::to_string(port));
        auto endpoint = net::connect(beast::get_lowest_layer(ws), endpoints);
        ws.next_layer().handshake(ssl::stream_base::client);
        ws.handshake(host + ":" + std::to_string(endpoint.port()), target);
        ws.write(net::buffer(message));

        beast::flat_buffer buffer;
        ws.read(buffer);
        ws.close(websocket::close_code::normal);

        return beast::buffers_to_string(buffer.data());
    }
}

int main() {
    ScopedSslSampleServer server;

    const auto httpsResponse = performHttpsGet(
        "localhost",
        server.port(),
        "/health",
        server.certificates().certificatePath()
    );
    require(httpsResponse.result() == http::status::ok, "Expected SSL sample server /health to return 200 OK.");
    require(
        httpsResponse.body() == "{\"secure\":true}",
        "Expected SSL sample server /health to return the configured JSON payload."
    );

    const auto wsResponse = performSecureWebSocketRoundTrip(
        "localhost",
        server.port(),
        "/node/test_room",
        "hello",
        server.certificates().certificatePath()
    );
    require(
        wsResponse == "Secure response hello",
        "Expected SSL sample server WebSocket route to return the configured secure response."
    );

    return 0;
}
