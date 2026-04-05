#include "main/client/beastnodewebsocketclient.h"

#include "main/server/beast.h"

#include <stdexcept>
#include <utility>

#if BEASTNODE_ENABLE_SSL
#include <boost/asio/ssl/host_name_verification.hpp>
#include <openssl/ssl.h>
#endif

namespace beastnode
{
#if BEASTNODE_ENABLE_SSL
    namespace
    {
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
    }
#endif

    class BeastNodeWebSocketClient::State
    {
    public:
        State()
            : ioContext(),
              resolver(ioContext) {
        }

        net::io_context ioContext;
        tcp::resolver resolver;
        std::unique_ptr<beast::websocket::stream<tcp::socket>> plainStream;
#if BEASTNODE_ENABLE_SSL
        std::unique_ptr<ssl::context> sslContext;
        std::unique_ptr<beast::websocket::stream<beast::ssl_stream<tcp::socket>>> sslStream;
#endif
    };

    BeastNodeWebSocketClient::BeastNodeWebSocketClient(const std::string& _host, const unsigned short _port)
        : mHost(_host),
          mPort(_port),
          mSsl(false),
          mVerifyPeer(true),
          mConnected(false),
          mCaCertificatePath(),
          mState(nullptr) {
    }

    BeastNodeWebSocketClient::~BeastNodeWebSocketClient() {
        closeNoexcept();
    }

    void BeastNodeWebSocketClient::connect(const std::string& _target) {
        if (mConnected) {
            throw std::runtime_error("WebSocket client is already connected.");
        }

        if (!mState) {
            mState = std::make_unique<State>();
        }

        const auto endpoints = mState->resolver.resolve(mHost, std::to_string(mPort));

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            mState->sslContext = std::make_unique<ssl::context>(ssl::context::tlsv12_client);
            mState->sslStream =
                std::make_unique<beast::websocket::stream<beast::ssl_stream<tcp::socket>>>(
                    mState->ioContext,
                    *mState->sslContext
                );
            configureTlsClient(
                mState->sslStream->next_layer(),
                *mState->sslContext,
                mHost,
                mVerifyPeer,
                mCaCertificatePath
            );

            const auto endpoint = net::connect(beast::get_lowest_layer(*mState->sslStream), endpoints);
            mState->sslStream->next_layer().handshake(ssl::stream_base::client);
            mState->sslStream->handshake(mHost + ":" + std::to_string(endpoint.port()), _target);
#endif
        } else {
            mState->plainStream = std::make_unique<beast::websocket::stream<tcp::socket>>(mState->ioContext);
            const auto endpoint = net::connect(mState->plainStream->next_layer(), endpoints);
            mState->plainStream->handshake(mHost + ":" + std::to_string(endpoint.port()), _target);
        }

        mConnected = true;
    }

    void BeastNodeWebSocketClient::send(const std::string& _message) {
        if (!mConnected || !mState) {
            throw std::runtime_error("WebSocket client is not connected.");
        }

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            mState->sslStream->text(true);
            mState->sslStream->write(net::buffer(_message));
#endif
        } else {
            mState->plainStream->text(true);
            mState->plainStream->write(net::buffer(_message));
        }
    }

    void BeastNodeWebSocketClient::send(const qbytearray_t& _message) {
        if (!mConnected || !mState) {
            throw std::runtime_error("WebSocket client is not connected.");
        }

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            mState->sslStream->binary(true);
            mState->sslStream->write(net::buffer(_message));
#endif
        } else {
            mState->plainStream->binary(true);
            mState->plainStream->write(net::buffer(_message));
        }
    }

    std::string BeastNodeWebSocketClient::receive() {
        if (!mConnected || !mState) {
            throw std::runtime_error("WebSocket client is not connected.");
        }

        beast::flat_buffer buffer;
        bool gotBinary = false;

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            mState->sslStream->read(buffer);
            gotBinary = mState->sslStream->got_binary();
#endif
        } else {
            mState->plainStream->read(buffer);
            gotBinary = mState->plainStream->got_binary();
        }

        if (gotBinary) {
            throw std::runtime_error("Received a binary WebSocket frame while waiting for text.");
        }

        return beast::buffers_to_string(buffer.data());
    }

    qbytearray_t BeastNodeWebSocketClient::receiveBinary() {
        if (!mConnected || !mState) {
            throw std::runtime_error("WebSocket client is not connected.");
        }

        beast::flat_buffer buffer;
        bool gotBinary = false;

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            mState->sslStream->read(buffer);
            gotBinary = mState->sslStream->got_binary();
#endif
        } else {
            mState->plainStream->read(buffer);
            gotBinary = mState->plainStream->got_binary();
        }

        if (!gotBinary) {
            throw std::runtime_error("Received a text WebSocket frame while waiting for binary.");
        }

        const auto responseText = beast::buffers_to_string(buffer.data());
        return qbytearray_t(responseText.begin(), responseText.end());
    }

    void BeastNodeWebSocketClient::close() {
        if (!mConnected || !mState) {
            return;
        }

        if (mSsl) {
#if !BEASTNODE_ENABLE_SSL
            throw std::logic_error("SSL client support requires building with BEASTNODE_ENABLE_SSL=ON.");
#else
            mState->sslStream->close(beast::websocket::close_code::normal);
#endif
        } else {
            mState->plainStream->close(beast::websocket::close_code::normal);
        }

        mConnected = false;
        mState = nullptr;
    }

    BeastNodeWebSocketClient::ScopedConnection BeastNodeWebSocketClient::scopedConnect(const std::string& _target) {
        return ScopedConnection(*this, _target);
    }

    void BeastNodeWebSocketClient::closeNoexcept() noexcept {
        if (!mConnected || !mState) {
            return;
        }

        try {
            if (mSsl) {
#if BEASTNODE_ENABLE_SSL
                mState->sslStream->close(beast::websocket::close_code::normal);
#endif
            } else {
                mState->plainStream->close(beast::websocket::close_code::normal);
            }
        } catch (...) {
            // Destructors must not throw.
        }

        mConnected = false;
        mState = nullptr;
    }
}
