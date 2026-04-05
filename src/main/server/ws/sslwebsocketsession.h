#ifndef BEASTNODE_MAIN_SERVER_WS_SSLWEBSOCKETSESSION_H_
#define BEASTNODE_MAIN_SERVER_WS_SSLWEBSOCKETSESSION_H_

#include "websocketsession.h"

#if BEASTNODE_ENABLE_SSL
namespace beastnode::ws
{
    /**
     * @brief Handles an SSL WebSocket connection.
     */
    class SslWebSocketSession
        : public WebSocketSession<SslWebSocketSession>,
          public std::enable_shared_from_this<SslWebSocketSession>
    {
    public:
        /**
         * @brief Create the SslWebsocketSession.
         */
        SslWebSocketSession(
            beast::ssl_stream<beast::tcp_stream>&& _stream,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : WebSocketSession<SslWebSocketSession>(_eventHandler),
              mStream(std::move(_stream)) {
        }

        /**
         * @brief Called by the base class.
         */
        beast::websocket::stream<beast::ssl_stream<beast::tcp_stream>>& stream() {
            return mStream;
        }

    private:
        beast::websocket::stream<beast::ssl_stream<beast::tcp_stream>> mStream;
    };
}
#endif

#endif // BEASTNODE_MAIN_SERVER_WS_SSLWEBSOCKETSESSION_H_
