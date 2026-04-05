#ifndef BEASTNODE_MAIN_SERVER_HTTP_NOSSLHTTPSESSION_H_
#define BEASTNODE_MAIN_SERVER_HTTP_NOSSLHTTPSESSION_H_

#include "httpsession.h"

namespace beastnode::http
{
    /**
     * @brief Handles a plain HTTP connection.
     */
    class NoSslHttpSession
        : public HttpSession<NoSslHttpSession>,
          public std::enable_shared_from_this<NoSslHttpSession>
    {
    public:
        /**
         * @brief Create the session.
         */
        NoSslHttpSession(
            beast::tcp_stream&& _stream,
            beast::flat_buffer&& _buffer,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : HttpSession<NoSslHttpSession>(std::move(_buffer), _sharedState, _eventHandler),
              mStream(std::move(_stream)) {
        }

        /**
         * @brief Start the session.
         */
        void run() {
            doRead();
        }

        /**
         * @brief Called by the base class.
         */
        beast::tcp_stream& stream() {
            return mStream;
        }

        /**
         * @brief Called by the base class.
         */
        beast::tcp_stream releaseStream() {
            return std::move(mStream);
        }

        /**
         * @brief Called by the base class.
         */
        void eof() {
            // Send a TCP shutdown
            beast::error_code errorCode;
            mStream.socket().shutdown(tcp::socket::shutdown_send, errorCode);

            // At this point the connection is closed gracefully
        }

    private:
        beast::tcp_stream mStream;
    };
}

#endif // BEASTNODE_MAIN_SERVER_HTTP_NOSSLHTTPSESSION_H_
