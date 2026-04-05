#include "beastnode.h"
#include "test_port_support.h"

#include <boost/asio.hpp>

#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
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

    class RawHttpServer
    {
    public:
        RawHttpServer(
            const std::string& responseBody,
            const std::vector<std::pair<std::string, std::string>>& responseHeaders = {}
        )
            : mPort(beastnode::test::acquireEphemeralPort()),
              mResponseBody(responseBody),
              mResponseHeaders(responseHeaders) {
            mThread = std::thread([this] {
                run();
            });

            waitUntilListening();
        }

        ~RawHttpServer() {
            if (mThread.joinable()) {
                mThread.join();
            }
        }

        std::string requestText() const {
            return mRequestText;
        }

        unsigned short port() const {
            return mPort;
        }

    private:
        void waitUntilListening() const {
            net::io_context ioContext;
            tcp::resolver resolver(ioContext);
            const auto endpoints = resolver.resolve("127.0.0.1", std::to_string(mPort));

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

            require(false, "HTTP test server did not start listening in time.");
        }

        void run() {
            net::io_context ioContext;
            tcp::acceptor acceptor(ioContext, tcp::endpoint(net::ip::make_address("127.0.0.1"), mPort));
            while (true) {
                tcp::socket socket(ioContext);
                acceptor.accept(socket);

                boost::system::error_code errorCode;
                std::string request;
                char buffer[1024];

                while (true) {
                    const auto bytesRead = socket.read_some(net::buffer(buffer), errorCode);
                    if (errorCode == net::error::eof) {
                        break;
                    }

                    if (errorCode) {
                        throw boost::system::system_error(errorCode);
                    }

                    request.append(buffer, buffer + bytesRead);

                    const auto headerEnd = request.find("\r\n\r\n");
                    if (headerEnd == std::string::npos) {
                        continue;
                    }

                    const auto contentLengthMarker = request.find("Content-Length:");
                    if (contentLengthMarker == std::string::npos) {
                        break;
                    }

                    const auto valueStart = contentLengthMarker + std::string("Content-Length:").size();
                    const auto valueEnd = request.find("\r\n", valueStart);
                    const auto contentLength = std::stoul(request.substr(valueStart, valueEnd - valueStart));
                    const auto bodyStart = headerEnd + 4;

                    if (request.size() >= bodyStart + contentLength) {
                        break;
                    }
                }

                if (request.empty()) {
                    continue;
                }

                mRequestText = request;

                std::string response = "HTTP/1.1 200 OK\r\n";
                for (const auto& [key, value] : mResponseHeaders) {
                    response += key + ": " + value + "\r\n";
                }
                response +=
                    "Content-Type: application/json\r\n"
                    "Content-Length: " + std::to_string(mResponseBody.size()) + "\r\n"
                    "Connection: close\r\n\r\n" + mResponseBody;
                net::write(socket, net::buffer(response), errorCode);
                socket.shutdown(tcp::socket::shutdown_both, errorCode);
                return;
            }
        }

        unsigned short mPort;
        std::string mResponseBody;
        std::vector<std::pair<std::string, std::string>> mResponseHeaders;
        std::string mRequestText;
        std::thread mThread;
    };

    std::size_t countHeader(
        const beastnode::BeastNodeHttpClient::ResponseHeaders& headers,
        const std::string& key,
        const std::string& value
    ) {
        return static_cast<std::size_t>(std::count_if(
            headers.begin(),
            headers.end(),
            [&](const auto& header) {
                return header.first == key && header.second == value;
            }
        ));
    }
}

int main() {
    {
        RawHttpServer server(
            "{\"ok\":true}",
            { { "Set-Cookie", "a=1" }, { "Set-Cookie", "b=2" } }
        );
        beastnode::BeastNodeHttpClient client("127.0.0.1", server.port());
        require(
            client.host() == "127.0.0.1",
            "Expected HTTP client host accessor to return the configured host."
        );
        require(
            client.port() == server.port(),
            "Expected HTTP client port accessor to return the configured port."
        );
        require(
            client.url() == "127.0.0.1:" + std::to_string(server.port()),
            "Expected HTTP client url accessor to return host:port."
        );
        require(!client.ssl(), "Expected HTTP client to report SSL disabled.");

        const auto response = client.get("/health");
        require(response.status == 200, "Expected HTTP client GET /health to return 200.");
        require(
            response.body == "{\"ok\":true}",
            "Expected HTTP client GET /health to return the configured JSON payload."
        );
        require(
            countHeader(response.headers, "Set-Cookie", "a=1") == 1,
            "Expected HTTP client response headers to preserve the first Set-Cookie value."
        );
        require(
            countHeader(response.headers, "Set-Cookie", "b=2") == 1,
            "Expected HTTP client response headers to preserve the second Set-Cookie value."
        );
        require(
            server.requestText().find("GET /health HTTP/1.1\r\n") != std::string::npos,
            "Expected GET request line to be preserved."
        );
    }

    {
        RawHttpServer server("{\"accepted\":true}");
        beastnode::BeastNodeHttpClient client("127.0.0.1", server.port());
        const auto response = client.post(
            "/echo",
            "{\"hello\":\"world\"}",
            { { "Content-Type", "application/json" }, { "X-Trace-Id", "abc-123" } }
        );

        require(response.status == 200, "Expected HTTP client POST /echo to return 200.");
        require(
            response.body == "{\"accepted\":true}",
            "Expected HTTP client POST /echo to return the raw server payload."
        );
        require(
            server.requestText().find("POST /echo HTTP/1.1\r\n") != std::string::npos,
            "Expected POST request line to be preserved."
        );
        require(
            server.requestText().find("X-Trace-Id: abc-123\r\n") != std::string::npos,
            "Expected custom POST header to be preserved."
        );
        require(
            server.requestText().find("{\"hello\":\"world\"}") != std::string::npos,
            "Expected POST request body to be transmitted."
        );
    }

    {
        RawHttpServer server("{\"patched\":true}");
        beastnode::BeastNodeHttpClient client("127.0.0.1", server.port());
        const auto response = client.patch("/patch", "{\"name\":\"updated\"}");

        require(response.status == 200, "Expected HTTP client PATCH /patch to return 200.");
        require(
            response.body == "{\"patched\":true}",
            "Expected HTTP client PATCH /patch to return the raw server payload."
        );
        require(
            server.requestText().find("PATCH /patch HTTP/1.1\r\n") != std::string::npos,
            "Expected PATCH request line to be preserved."
        );
        require(
            server.requestText().find("{\"name\":\"updated\"}") != std::string::npos,
            "Expected PATCH request body to be transmitted."
        );
    }

    return 0;
}
