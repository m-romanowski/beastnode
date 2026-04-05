#ifndef BEASTNODE_MAIN_SERVER_EVENTHANDLER_H_
#define BEASTNODE_MAIN_SERVER_EVENTHANDLER_H_

#include "type/typedef.h"
#include "main/signal.h"
#include "main/server/isession.h"
#include "main/common/httpresponse.h"
#include <memory>
#include <functional>

namespace beastnode
{
    /**
     * @brief
     * The EventHandler class is a handler for communication between the http / websocket
     * sessions and main server implementation.
     *
     * [ Signals ]
     *     onAccept(ISession&, string_ptr_t) - established websocket handshakes
     *     onTextMessage(ISession&, const string_ptr_t, string_ptr_t) - websocket text messages event handler
     *     onBinaryMessage(ISession&, const sqbytearray_ptr_t, qbytearray_ptr_t)
     *         - websocket binary messages event handler
     *     onPing(ISession&, const string_ptr_t) - websocket ping frames event handler
     *     onPong(ISession&, const string_ptr_t) - websocket pong frames event handler
     *     onClose(ISession&) - websocket closed connections event handler
     *
     * [ Callbacks ]
     *     onHttpRequest(void(request_ptr_t, response_ptr_t, std::function<void()) - http routing callback handler
     */
    class EventHandler
    {
    public:
        EventHandler() = default;
        ~EventHandler() = default;

        /**
         * @brief A signal is emitted when the client successfully connects.
         *
         * @param _session - Session handler (http / websocket)
         * @param _response - Optional response to the client
         */
        signals::signal<void(ISession& _session, const qstring_ptr_t _response)> onAccept;

        /**
         * @brief Informs about an incoming text message from the client.
         *
         * @param _session - Session handler (http / websocket)
         * @param _request - Incoming message from the client
         * @param _response - Optional callback response to the client
         */
        signals::signal<void(ISession& _session, const qstring_ptr_t _request, const qstring_ptr_t _response)>
            onTextMessage;

        /**
         * @brief Informs about an incoming binary message from the client.
         *
         * @param _session - Session handler (http / websocket)
         * @param _request - Incoming message from the client
         * @param _response - Optional callback response to the client
         */
        signals::signal<void(ISession& _session, const qbytearray_ptr_t _request, const qbytearray_ptr_t _response)>
            onBinaryMessage;

        /**
         * @brief Informs about an incoming ping frame from the client.
         *
         * @param _session - Session handler (http / websocket)
         * @param _payload - Ping frame payload (can be empty)
         */
        signals::signal<void(ISession& _session, const qstring_ptr_t _payload)> onPing;

        /**
         * @brief Informs about an incoming pong frame from the client.
         *
         * @param _session - Session handler (http / websocket)
         * @param _payload - Pong frame payload (can be empty)
         */
        signals::signal<void(ISession& _session, const qstring_ptr_t _payload)> onPong;

        /**
         * @brief Informs a closed connection.
         *
         * @param _session - Session handler (http / websocket)
         */
        signals::signal<void(ISession& _session)> onClose;

        /**
         * @brief Http request handler. Can be use for web server reouting (like REST).
         *
         * @param void(request_ptr_t, response_ptr_t, std::function<void()> - callback handler
         */
        std::function<void(request_ptr_t, response_ptr_t, std::function<void()> _send)> onHttpRequest;

        void reset() {
            onAccept.disconnect_all_slots();
            onTextMessage.disconnect_all_slots();
            onBinaryMessage.disconnect_all_slots();
            onPing.disconnect_all_slots();
            onPong.disconnect_all_slots();
            onClose.disconnect_all_slots();
            onHttpRequest = nullptr;
        }

    private:
        EventHandler(const EventHandler&) = delete;
        EventHandler& operator=(const EventHandler&) = delete;
    };
}

#endif // BEASTNODE_MAIN_SERVER_EVENTHANDLER_H_
