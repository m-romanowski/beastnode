#ifndef BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSIONRUNNER_H_
#define BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSIONRUNNER_H_

#include "nosslwebsocketsession.h"
#if BEASTNODE_ENABLE_SSL
#include "sslwebsocketsession.h"
#endif

namespace beastnode::ws
{
    template<class Body, class Allocator>
    void runWebSocketSession(
        beast::tcp_stream _stream,
        beast::http::request<Body, beast::http::basic_fields<Allocator>> _request,
        const std::shared_ptr<EventHandler> _eventHandler
    ) {
        std::make_shared<NoSslWebSocketSession>(std::move(_stream), _eventHandler)->run(std::move(_request));
    }

#if BEASTNODE_ENABLE_SSL
    template<class Body, class Allocator>
    void runWebSocketSession(
        beast::ssl_stream<beast::tcp_stream> _stream,
        beast::http::request<Body, beast::http::basic_fields<Allocator>> _request,
        const std::shared_ptr<EventHandler> _eventHandler
    ) {
        std::make_shared<SslWebSocketSession>(std::move(_stream), _eventHandler)->run(std::move(_request));
    }
#endif
}

#endif // BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSIONRUNNER_H_
