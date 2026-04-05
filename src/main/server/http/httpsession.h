#ifndef BEASTNODE_MAIN_SERVER_HTTP_HTTPSESSION_H_
#define BEASTNODE_MAIN_SERVER_HTTP_HTTPSESSION_H_

#include "util/utils.h"
#include "main/server/beast.h"
#include "main/server/eventhandler.h"
#include "main/server/isession.h"
#include "main/server/sharedstate.h"
#include "main/server/ws/websocketsessionrunner.h"

namespace beastnode::http
{
    /**
     * @brief
     * Handles an HTTP server connection.
     * This uses the Curiously Recurring Template Pattern so that the same code works
     * with both SSL streams and regular sockets.
     */
    template <class Derived>
    class HttpSession
    {
    public:
        /**
         * @brief Construct the session.
         */
        HttpSession(
            beast::flat_buffer _buffer,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        );

        void doRead();
        void onRead(beast::error_code _errorCode, std::size_t _byteTransfered);
        void onWrite(bool _close, beast::error_code _errorCode, std::size_t _byteTransfered);

    protected:
        beast::flat_buffer mBuffer;

    private:
        /**
         * @brief
         * Access the derived class, this is part of the Curiously Recurring Template Pattern idiom.
         */
        Derived& derived() {
            return static_cast<Derived&>(*this);
        }

        /**
         * @brief This queue is used for HTTP pipelining.
         */
        class HttpQueue
        {
        public:
            explicit HttpQueue(HttpSession& _session)
                : mSession(_session) {
                assert(mLimit > 0 && "Queue limit must be positive");
                mItems.reserve(mLimit);
            }

            /**
             * @brief Returns `true` if we have reached the queue limit.
             */
            bool isFull() const;

            /**
             * @brief Called when a message finishes sending.
             *
             * @return Returns `true` if the caller should initiate a read
             */
            bool onWrite();

            /**
             * @brief Called by the HTTP handler to send a response.
             */
            template<bool isRequest, class Body, class Fields>

            /**
             * @brief Called by the HTTP handler to send a response.
             */
            void operator()(beast::http::message<isRequest, Body, Fields>&& _message);

        private:
            // The type-erased, saved work item.
            struct IWorkItem
            {
                virtual ~IWorkItem() = default;
                virtual void operator()() = 0;
            };

            HttpSession& mSession;
            std::vector<std::unique_ptr<IWorkItem>> mItems;
            static constexpr unsigned int mLimit = 8;
        };

        HttpQueue mQueue;
        std::shared_ptr<SharedState> mSharedState;
        std::shared_ptr<EventHandler> mEventHandler;

        /* The parser is stored in an optional container so we can construct it
         * from scratch it at the beginning of each new message.
         */
        boost::optional<beast::http::request_parser<beast::http::string_body>> mParser;
    };
}

#include "tpp/httpsession.tpp"
#endif // BEASTNODE_MAIN_SERVER_HTTP_HTTPSESSION_H_
