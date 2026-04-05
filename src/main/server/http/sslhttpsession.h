#ifndef BEASTNODE_MAIN_SERVER_HTTP_SSLHTTPSESSION_H_
#define BEASTNODE_MAIN_SERVER_HTTP_SSLHTTPSESSION_H_

#include "httpsession.h"

#if BEASTNODE_ENABLE_SSL
namespace beastnode::http
{
    /**
     * @brief Handles an SSL HTTP connection.
     */
    class SslHttpSession
        : public HttpSession<SslHttpSession>,
          public std::enable_shared_from_this<SslHttpSession>
    {
    public:
        /**
         * @brief Create the http_session.
         */
        SslHttpSession(
            beast::tcp_stream&& _stream,
            boost::asio::ssl::context& _context,
            beast::flat_buffer&& _buffer,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : HttpSession<SslHttpSession>(std::move(_buffer), _sharedState, _eventHandler),
              mStream(std::move(_stream), _context) {
        }

        /**
         * @brief Start the session.
         */
        void run() {
            // Set the timeout.
            beast::get_lowest_layer(mStream).expires_after(std::chrono::seconds(30));

            /* Perform the SSL handshake
             * Note, this is the buffered version of the handshake.
             */
            mStream.async_handshake(
                boost::asio::ssl::stream_base::server,
                mBuffer.data(),
                beast::bind_front_handler(&SslHttpSession::onHandshake, shared_from_this())
            );
        }

        /**
         * @brief Called by the base class.
         */
        beast::ssl_stream<beast::tcp_stream>& stream() {
            return mStream;
        }

        /**
         * @brief Called by the base class.
         */
        beast::ssl_stream<beast::tcp_stream> releaseStream() {
            return std::move(mStream);
        }

        /**
         * @brief Called by the base class.
         */
        void eof() {
            // Set the timeout.
            beast::get_lowest_layer(mStream).expires_after(std::chrono::seconds(30));

            // Perform the SSL shutdown
            mStream.async_shutdown(beast::bind_front_handler(&SslHttpSession::onShutdown, shared_from_this()));
        }

    private:
        void onHandshake(beast::error_code _errorCode, std::size_t _bytesUsed) {
            if (_errorCode) {
                return util::debug(_errorCode, "handshake");
            }

            // Consume the portion of the buffer used by the handshake
            mBuffer.consume(_bytesUsed);

            doRead();
        }

        void onShutdown(beast::error_code _errorCode) {
            if (_errorCode) {
                return util::debug(_errorCode, "shutdown");
            }

            // At this point the connection is closed gracefully
        }

        beast::ssl_stream<beast::tcp_stream> mStream;
    };
}
#endif

#endif // BEASTNODE_MAIN_SERVER_HTTP_SSLHTTPSESSION_H_
