#ifndef BEASTNODE_MAIN_SERVER_WS_NOSSLWEBSOCKETSESSION_H_
#define BEASTNODE_MAIN_SERVER_WS_NOSSLWEBSOCKETSESSION_H_

#include "websocketsession.h"

namespace beastnode::ws
{
    /**
     * @brief Handles a plain WebSocket connection (no ssl).
     */
    class NoSslWebSocketSession
        : public WebSocketSession<NoSslWebSocketSession>,
          public std::enable_shared_from_this<NoSslWebSocketSession>
    {
    public:
        /**
         * @brief Create the session.
         */
        NoSslWebSocketSession(beast::tcp_stream&& _stream, const std::shared_ptr<EventHandler> _eventHandler)
            : WebSocketSession<NoSslWebSocketSession>(_eventHandler),
              mStream(std::move(_stream)) {
        }

        /**
         * @brief Called by the base class.
         */
        beast::websocket::stream<beast::tcp_stream>& stream() {
            return mStream;
        }

    private:
        beast::websocket::stream<beast::tcp_stream> mStream;
    };
}

#endif // BEASTNODE_MAIN_SERVER_WS_NOSSLWEBSOCKETSESSION_H_
