#ifndef BEASTNODE_MAIN_SERVER_HTTP_HTTPSESSION_TPP_
#define BEASTNODE_MAIN_SERVER_HTTP_HTTPSESSION_TPP_

#include "main/server/eventhandler.h"

namespace beastnode::http
{
    template <class Derived>
    HttpSession<Derived>::HttpSession(
        beast::flat_buffer _buffer,
        const std::shared_ptr<SharedState> _sharedState,
        const std::shared_ptr<EventHandler> _eventHandler
    )
        : mBuffer(std::move(_buffer)),
          mQueue(*this),
          mSharedState(_sharedState),
          mEventHandler(_eventHandler) {
    }

    template <class Derived>
    bool HttpSession<Derived>::HttpQueue::isFull() const {
        return mItems.size() >= mLimit;
    }

    template <class Derived>
    bool HttpSession<Derived>::HttpQueue::onWrite() {
        assert(!mItems.empty());

        const auto wasFull = isFull();
        mItems.erase(mItems.begin());

        if (!mItems.empty()) {
            (*mItems.front())();
        }

        return wasFull;
    }

    template <class Derived>
    template <bool isRequest, class Body, class Fields>
    void HttpSession<Derived>::HttpQueue::operator()(beast::http::message<isRequest, Body, Fields>&& _message) {
        struct WorkItem : IWorkItem
        {
            WorkItem(HttpSession& _session, beast::http::message<isRequest, Body, Fields>&& _message)
                : mSession(_session),
                  mMessage(std::move(_message)) {
            }

            void operator()() {
                beast::http::async_write(
                    mSession.derived().stream(),
                    mMessage,
                    beast::bind_front_handler(
                        &HttpSession::onWrite,
                        mSession.derived().shared_from_this(),
                        mMessage.need_eof()
                    )
                );
            }

            HttpSession& mSession;
            beast::http::message<isRequest, Body, Fields> mMessage;
        };

        // Allocate and store the work.
        mItems.push_back(boost::make_unique<WorkItem>(mSession, std::move(_message)));

        // If there was no previous work, start this one.
        if (mItems.size() == 1) {
            (*mItems.front())();
        }
    }

    template <class Derived>
    void HttpSession<Derived>::doRead() {
        // Construct a new parser for each message.
        mParser.emplace();

        /* Apply a reasonable limit to the allowed size
         * of the body in bytes to prevent abuse.
         */
        mParser->body_limit(mSharedState->httpBodyLimit);

        // Set the timeout.
        beast::get_lowest_layer(derived().stream()).expires_after(std::chrono::seconds(mSharedState->httpTimeout));

        // Read a request using the parser-oriented interface.
        beast::http::async_read(
            derived().stream(),
            mBuffer,
            *mParser,
            beast::bind_front_handler(&HttpSession::onRead, derived().shared_from_this())
        );
    }

    template <class Derived>
    void HttpSession<Derived>::onRead(beast::error_code _errorCode, std::size_t _byteTransfered) {
        boost::ignore_unused(_byteTransfered);

        // This means they closed the connection.
        if (_errorCode == beast::http::error::end_of_stream) {
            return derived().eof();
        }

        if (_errorCode) {
            return util::debug(_errorCode, "http read");
        }

        // Get message header from the parser.
        auto http_request = mParser->get();

        // Preparse request / response.
        auto request = std::make_shared<HttpRequest>();
        auto response = std::make_shared<HttpResponse>(request);

        // Add specified request header data
        request->addHeaderItem("Target", std::string(http_request.target()));
        request->addHeaderItem("KeepAlive", http_request.keep_alive());
        request->addHeaderItem("Method", std::string(http_request.method_string()));
        request->addHeaderItem("Version", http_request.version());
        request->addHeaderItem("Upgrade", beast::websocket::is_upgrade(http_request));
        request->addHeaderItem("Body", http_request.body());

        // and rest of header data.
        for(const auto& field : http_request) {
            const std::string name = boost::beast::http::to_string(field.name()).data();
            const std::string value(field.value().data(), field.value().size());

            request->addHeaderItem(name, value);
        }

        if (mEventHandler->onHttpRequest) {
            mEventHandler->onHttpRequest(request, response, [&]() {
                /* Check if response was marked as the websocket upgrade.
                 * If was, we just move context to WebSocket session without
                 * send response here. (We can reject connection by e.g.
                 * additional client auhorization like OAuth2 header token.
                 */
                if (!response->shouldMakeWebSocketSessionUpgrade()) {
                    mQueue(std::move(response->dispatch()));
                }
            });
        }
        else {
            response->makeNotImplementedResponse("No HTTP request handler configured.");
            mQueue(std::move(response->dispatch()));
        }

        if (response->shouldMakeWebSocketSessionUpgrade()) {
            /* Disable the timeout.
             * The websocket::stream uses it's own timeout settings.
             */
            beast::get_lowest_layer(derived().stream()).expires_never();

            /* Create a websocket session, transferring ownership
             * of both the socket and the HTTP request.
             */
            return ws::runWebSocketSession(
                derived().releaseStream(),
                mParser->release(),
                mEventHandler
            );
        }

        // If we aren't at the queue limit, try to pipeline another request.
        if (!mQueue.isFull()) {
            doRead();
        }
    }

    template <class Derived>
    void HttpSession<Derived>::onWrite(bool _close, beast::error_code _errorCode, std::size_t _byteTransfered) {
        boost::ignore_unused(_byteTransfered);

        if (_errorCode) {
            return util::debug(_errorCode, "write");
        }

        if (_close) {
            /* This means we should close the connection, usually because the response indicated
             * the "Connection: close" semantic.
             */
            return derived().eof();
        }

        // Inform the queue that a write completed.
        if (mQueue.onWrite()) {
            // Read another request.
            doRead();
        }
    }
}

#endif // BEASTNODE_MAIN_SERVER_HTTP_HTTPSESSION_TPP_
