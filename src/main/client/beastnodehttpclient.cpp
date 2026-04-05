#include "main/client/beastnodehttpclient.h"

#include "main/server/beast.h"

#include <stdexcept>

#if BEASTNODE_ENABLE_SSL
#include <boost/asio/ssl/host_name_verification.hpp>
#include <openssl/ssl.h>
#endif

namespace beastnode
{
    namespace
    {
        beast::http::verb httpVerbFromString(const std::string& method) {
            const auto verb = beast::http::string_to_verb(method);
            if (verb == beast::http::verb::unknown) {
                throw std::invalid_argument("Unsupported HTTP method: " + method);
            }

            return verb;
        }

#if BEASTNODE_ENABLE_SSL
        template <class SslStream>
        void configureTlsClient(SslStream& stream, ssl::context& context, const std::string& host,
            const bool verifyPeer, const std::string& caCertificatePath) {
            if (!SSL_set_tlsext_host_name(stream.native_handle(), host.c_str())) {
                throw std::runtime_error("Failed to configure TLS server name indication.");
            }

            if (!caCertificatePath.empty()) {
                context.load_verify_file(caCertificatePath);
            } else if (verifyPeer) {
                context.set_default_verify_paths();
            }

            stream.set_verify_mode(verifyPeer ? ssl::verify_peer : ssl::verify_none);
            if (verifyPeer) {
                stream.set_verify_callback(ssl::host_name_verification(host));
            }
        }

#endif
    }

    BeastNodeHttpClient::Response BeastNodeHttpClient::request(
        const std::string& _method,
        const std::string& _target,
        const std::string& _body,
        const RequestHeaders& _headers
    ) {
        net::io_context ioContext;
        tcp::resolver resolver(ioContext);
        const auto endpoints = resolver.resolve(mHost, std::to_string(mPort));

        beast::http::request<beast::http::string_body> request{ httpVerbFromString(_method), _target, 11 };
        request.set(beast::http::field::host, mHost);
        request.set(beast::http::field::user_agent, "beastnode-http-client");
        for (const auto& [key, value] : _headers) {
            request.set(key, value);
        }
        request.body() = _body;
        request.prepare_payload();

        beast::flat_buffer buffer;
        beast::http::response<beast::http::string_body> response;

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            ssl::context context(ssl::context::tlsv12_client);

            beast::ssl_stream<beast::tcp_stream> stream(ioContext, context);
            configureTlsClient(stream, context, mHost, mVerifyPeer, mCaCertificatePath);
            beast::get_lowest_layer(stream).connect(endpoints);
            stream.handshake(ssl::stream_base::client);

            beast::http::write(stream, request);
            beast::http::read(stream, buffer, response);

            beast::error_code errorCode;
            stream.shutdown(errorCode);
#endif
        } else {
            beast::tcp_stream stream(ioContext);
            stream.connect(endpoints);

            beast::http::write(stream, request);
            beast::http::read(stream, buffer, response);

            beast::error_code errorCode;
            stream.socket().shutdown(tcp::socket::shutdown_both, errorCode);
        }

        Response output{
            response.result_int(),
            response.body(),
            {}
        };

        for (const auto& field : response.base()) {
            output.headers.emplace_back(
                std::string(field.name_string()),
                std::string(field.value())
            );
        }

        return output;
    }

    BeastNodeHttpClient::Response BeastNodeHttpClient::get(
        const std::string& _target,
        const RequestHeaders& _headers
    ) {
        return request("GET", _target, "", _headers);
    }

    BeastNodeHttpClient::Response BeastNodeHttpClient::post(
        const std::string& _target,
        const std::string& _body,
        const RequestHeaders& _headers
    ) {
        return request("POST", _target, _body, _headers);
    }

    BeastNodeHttpClient::Response BeastNodeHttpClient::put(
        const std::string& _target,
        const std::string& _body,
        const RequestHeaders& _headers
    ) {
        return request("PUT", _target, _body, _headers);
    }

    BeastNodeHttpClient::Response BeastNodeHttpClient::patch(
        const std::string& _target,
        const std::string& _body,
        const RequestHeaders& _headers
    ) {
        return request("PATCH", _target, _body, _headers);
    }

    BeastNodeHttpClient::Response BeastNodeHttpClient::del(
        const std::string& _target,
        const RequestHeaders& _headers
    ) {
        return request("DELETE", _target, "", _headers);
    }
}
