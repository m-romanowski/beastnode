#ifndef BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSION_H_
#define BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSION_H_

#include "util/utils.h"
#include "main/server/eventhandler.h"
#include "main/server/isession.h"

namespace beastnode::ws
{
    /**
     * @brief
     * This uses the Curiously Recurring Template Pattern so that the same code works
     * with both SSL streams and regular sockets.
     */
    template <class Derived>
    class WebSocketSession
        : public ISession
    {
    public:
        explicit WebSocketSession(const std::shared_ptr<EventHandler> _eventHandler)
            : mEventHandler(_eventHandler) {
        }

        struct Message
        {
            bool isBinary;
            std::shared_ptr<std::string> text;
            qbytearray_ptr_t binary;
        };

        void doSend(const std::shared_ptr<std::string> _buffer);
        void doSend(const qbytearray_ptr_t _buffer);
        void doPing(const beast::websocket::ping_data& _payload);
        void doPong(const beast::websocket::ping_data& _payload);
        void doClose(const beast::websocket::close_reason& _closeReason);

        void setBinaryFrame();
        void setTextFrame();

        /**
         * @brief Start the asynchronous operation
         */
        template<class Body, class Allocator>
        void run(beast::http::request<Body, beast::http::basic_fields<Allocator>> _request);

    private:
        /**
         * @brief Access the derived class, this is part of the Curiously Recurring Template Pattern idiom.
         */
        Derived& derived() {
            return static_cast<Derived&>(*this);
        }

        bool isCurrentlyWriting();

        /**
         * @brief Start the asynchronous operation.
         */
        template <class Body, class Allocator>
        void doAccept(beast::http::request<Body, beast::http::basic_fields<Allocator>> _request);
        void onAccept(const beast::error_code _errorCode);

        void doRead();
        void onRead(const beast::error_code _errorCode, std::size_t _byteTransfered);

        void onSend(const std::shared_ptr<Message> _buffer);
        void onWrite(const beast::error_code _errorCode, std::size_t _byteTransfered);

        void onPing(const beast::error_code _errorCode);
        void onPong(const beast::error_code _errorCode);
        void onClose(const beast::error_code _errorCode);
        void onFrameControl(const beast::websocket::frame_type _kind, const beast::string_view _payload);

        std::shared_ptr<EventHandler> mEventHandler;
        beast::flat_buffer mInputBuffer;
        std::vector<std::shared_ptr<Message>> mMessageQueue;
    };
}

#include "tpp/websocketsession.tpp"
#endif // BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSION_H_
