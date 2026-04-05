#ifndef BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSION_TPP_
#define BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSION_TPP_

namespace beastnode::ws
{
    template <class Derived>
    bool WebSocketSession<Derived>::isCurrentlyWriting() {
        // Are we already writing?
        if (mMessageQueue.size() > 1) {
            return true;
        }

        return false;
    }

    template <class Derived>
    template <class Body, class Allocator>
    void WebSocketSession<Derived>::doAccept(
        beast::http::request<Body, beast::http::basic_fields<Allocator>> _request
    ) {
        // Set suggested timeout settings for the websocket.
        derived().stream().set_option(
            beast::websocket::stream_base::timeout::suggested(beast::role_type::server)
        );

        // Set a decorator to change the server of the handshake.
        derived().stream().set_option(
            beast::websocket::stream_base::decorator([](beast::websocket::response_type& res) {
                res.set(
                    beast::http::field::server,
                    std::string(BOOST_BEAST_VERSION_STRING) + " nodebeast"
                );
            })
        );

        // Control frame (e.g. ping, pong).
        derived().stream().control_callback(
            beast::bind_front_handler(&WebSocketSession::onFrameControl, derived().shared_from_this())
        );

        // Accept the websocket handshake.
        derived().stream().async_accept(
            _request,
            beast::bind_front_handler(&WebSocketSession::onAccept, derived().shared_from_this())
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onAccept(const beast::error_code _errorCode) {
        if (_errorCode) {
            return util::debug(_errorCode, "accept");
        }

        // Optional response for the client.
        std::shared_ptr<std::string> outputBuffer = std::make_shared<std::string>();
        mEventHandler->onAccept(*this, outputBuffer);

        // If response was specified, just send immediately message. Otherwise read next message.
        if (outputBuffer->size() > 0) {
            doSend(outputBuffer);
        } else {
            doRead();
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::doRead() {
        // Read a message into our buffer.
        derived().stream().async_read(
            mInputBuffer,
            beast::bind_front_handler(&WebSocketSession::onRead, derived().shared_from_this())
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onRead(const beast::error_code _errorCode, std::size_t _byteTransfered) {
        boost::ignore_unused(_byteTransfered);

        // This indicates that the WebsocketSession was closed.
        if (_errorCode == beast::websocket::error::closed) {
            return;
        }

        if (_errorCode) {
            // E.g. connection was closed by endpoint.
            util::debug(_errorCode, "ws read");

            return;
        }

        if (derived().stream().got_text()) {
            qstring_ptr_t inputBuffer = std::make_shared<std::string>(
                util::bufferToString(mInputBuffer)
            );

            // Buffer for optional text message.
            qstring_ptr_t outputBuffer = std::make_shared<std::string>();
            mEventHandler->onTextMessage(*this, inputBuffer, outputBuffer);

            // Clear the buffer.
            mInputBuffer.consume(mInputBuffer.size());

            if (outputBuffer->size() > 0) {
                doSend(outputBuffer);
            } else {
                doRead();
            }
        }

        if (derived().stream().got_binary()) {
            qbytearray_ptr_t inputBuffer = std::make_shared<qbytearray_t>(
                util::bufferToByteArray(mInputBuffer)
            );

            qbytearray_ptr_t outputBuffer = std::make_shared<qbytearray_t>();
            mEventHandler->onBinaryMessage(*this, inputBuffer, outputBuffer);

            mInputBuffer.consume(mInputBuffer.size());

            if (!outputBuffer->empty()) {
                doSend(outputBuffer);
            } else {
                doRead();
            }
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::doSend(const std::shared_ptr<std::string> _buffer) {
        /* Post our work to the strand, this ensures that the members of `this` will not be
         * accessed concurrently.
         */
        net::post(
            derived().stream().get_executor(),
            beast::bind_front_handler(
                &WebSocketSession::onSend,
                derived().shared_from_this(),
                std::make_shared<Message>(Message{ false, _buffer, nullptr })
            )
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::doSend(const qbytearray_ptr_t _buffer) {
        net::post(
            derived().stream().get_executor(),
            beast::bind_front_handler(
                &WebSocketSession::onSend,
                derived().shared_from_this(),
                std::make_shared<Message>(Message{ true, nullptr, _buffer })
            )
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onSend(const std::shared_ptr<Message> _buffer) {
        // Always add to queue.
        mMessageQueue.push_back(_buffer);

        if (isCurrentlyWriting()) {
            return;
        }

        derived().stream().binary(mMessageQueue.front()->isBinary);

        // We are not currently writing, so send this immediately.
        derived().stream().async_write(
            mMessageQueue.front()->isBinary
                ? net::buffer(*mMessageQueue.front()->binary)
                : net::buffer(*mMessageQueue.front()->text),
            beast::bind_front_handler(&WebSocketSession::onWrite, derived().shared_from_this())
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onWrite(const beast::error_code _errorCode, std::size_t _byteTransfered) {
        boost::ignore_unused(_byteTransfered);

        if (_errorCode) {
            return util::debug(_errorCode, "write");
        }

        // Remove the message from the queue.
        mMessageQueue.erase(mMessageQueue.begin());

        // Send the next message if any
        if (!mMessageQueue.empty()) {
            derived().stream().binary(mMessageQueue.front()->isBinary);
            derived().stream().async_write(
                mMessageQueue.front()->isBinary
                    ? net::buffer(*mMessageQueue.front()->binary)
                    : net::buffer(*mMessageQueue.front()->text),
                beast::bind_front_handler(&WebSocketSession::onWrite, derived().shared_from_this())
            );
        } else {
            // Otherwise we can read the next message.
            doRead();
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::doPing(const beast::websocket::ping_data& _payload) {
        // Set the timeout.
        beast::get_lowest_layer(derived().stream()).expires_after(std::chrono::seconds(30));

        derived().stream().async_ping(
            _payload,
            beast::bind_front_handler(&WebSocketSession::onPing, derived().shared_from_this())
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onPing(const beast::error_code _errorCode) {
        if (_errorCode) {
            return util::debug(_errorCode, "ping");
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::doPong(const beast::websocket::ping_data& _payload) {
        // Set the timeout.
        beast::get_lowest_layer(derived().stream()).expires_after(std::chrono::seconds(30));

        derived().stream().async_pong(
            _payload,
            beast::bind_front_handler(&WebSocketSession::onPing, derived().shared_from_this())
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onPong(const beast::error_code _errorCode) {
        if (_errorCode) {
            return util::debug(_errorCode, "pong");
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::doClose(const beast::websocket::close_reason& _closeReason) {
        // Set the timeout.
        beast::get_lowest_layer(derived().stream()).expires_after(std::chrono::seconds(30));

        derived().stream().async_close(
            _closeReason,
            beast::bind_front_handler(&WebSocketSession::onClose, derived().shared_from_this())
        );
    }

    template <class Derived>
    void WebSocketSession<Derived>::onClose(const beast::error_code _errorCode) {
        if (_errorCode) {
            return util::debug(_errorCode, "close");
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::onFrameControl(beast::websocket::frame_type _kind, beast::string_view _payload) {
        switch(_kind) {
            case beast::websocket::frame_type::ping:
                mEventHandler->onPing(
                    *this,
                    std::make_shared<std::string>(_payload.data(), _payload.size())
                );
                break;
            case beast::websocket::frame_type::pong:
                mEventHandler->onPong(
                    *this,
                    std::make_shared<std::string>(_payload.data(), _payload.size())
                );
                break;
            case beast::websocket::frame_type::close:
            default:
                mEventHandler->onClose(*this);
                break;
        }
    }

    template <class Derived>
    void WebSocketSession<Derived>::setBinaryFrame() {
        derived().stream().binary(true);
    }

    template <class Derived>
    void WebSocketSession<Derived>::setTextFrame() {
        derived().stream().text(true);
    }

    template <class Derived>
    template <class Body, class Allocator>
    void WebSocketSession<Derived>::run(beast::http::request<Body, beast::http::basic_fields<Allocator>> _request) {
        // Accept the websocket upgrade request.
        doAccept(std::move(_request));
    }
}

#endif // BEASTNODE_MAIN_SERVER_WS_WEBSOCKETSESSION_TPP_
