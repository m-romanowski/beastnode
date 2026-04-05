#ifndef BEASTNODE_MAIN_SERVER_LISTENER_H_
#define BEASTNODE_MAIN_SERVER_LISTENER_H_

#include "sessiondetector.h"
#include <atomic>

namespace beastnode
{
    /**
     * @brief Accepts incoming connections and launches the sessions
     */
    class Listener
        : public std::enable_shared_from_this<Listener>
    {
    public:
#if BEASTNODE_ENABLE_SSL
        Listener(
            net::io_context& _IOContext,
            ssl::context& _context,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : mIsRunning(false),
              mIOContext(_IOContext),
              mContext(_context),
              mAcceptor(net::make_strand(_IOContext)),
              mSharedState(_sharedState),
              mEventHandler(_eventHandler) {
        }
#else
        Listener(
            net::io_context& _IOContext,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : mIsRunning(false),
              mIOContext(_IOContext),
              mAcceptor(net::make_strand(_IOContext)),
              mSharedState(_sharedState),
              mEventHandler(_eventHandler) {
        }
#endif

        /**
         * @brief Start accepting incoming connections
         */
        void run(tcp::endpoint _endPoint) {
            if (mIsRunning) {
                return;
            }

            beast::error_code errorCode;

            // Open the acceptor
            mAcceptor.open(_endPoint.protocol(), errorCode);
            if (errorCode) {
                util::debug(errorCode, "open");
                return;
            }

            // Allow address reuse
            mAcceptor.set_option(net::socket_base::reuse_address(true), errorCode);
            if (errorCode) {
                util::debug(errorCode, "set_option");
                return;
            }

            // Bind to the server address
            mAcceptor.bind(_endPoint, errorCode);
            if (errorCode) {
                util::debug(errorCode, "bind");
                return;
            }

            // Start listening for connections
            mAcceptor.listen(net::socket_base::max_listen_connections, errorCode);
            if (errorCode) {
                util::debug(errorCode, "listen");
                return;
            }

            mIsRunning = true;
            accept();
        }

        /**
         * @brief Stop listening for the new connections
         */
        void stop() {
            if (!mIsRunning) {
                return;
            }

            mIsRunning = false;
            boost::system::error_code errorCode;
            mAcceptor.close(errorCode);

            if (errorCode) {
                util::debug(errorCode, "close");
            }
        }

    private:
        void accept() {
            if (!mIsRunning) {
                return;
            }

            // The new connection gets its own strand
            mAcceptor.async_accept(
                net::make_strand(mIOContext),
                beast::bind_front_handler(&Listener::onAccept, shared_from_this())
            );
        }

        void onAccept(beast::error_code _errorCode, tcp::socket _socket) {
            if (_errorCode) {
                if (_errorCode != net::error::operation_aborted) {
                    util::debug(_errorCode, "accept");
                }
            }
            else {
                // Create the detector HttpSession and run it
#if BEASTNODE_ENABLE_SSL
                std::make_shared<SessionDetector>(
                    std::move(_socket),
                    mContext,
                    mSharedState,
                    mEventHandler
                )->run();
#else
                std::make_shared<SessionDetector>(
                    std::move(_socket),
                    mSharedState,
                    mEventHandler
                )->run();
#endif
            }

            // Accept another connection
            if (mIsRunning) {
                accept();
            }
        }

        std::atomic<bool> mIsRunning;
        net::io_context& mIOContext;
#if BEASTNODE_ENABLE_SSL
        ssl::context& mContext;
#endif
        tcp::acceptor mAcceptor;
        std::shared_ptr<SharedState> mSharedState;
        std::shared_ptr<EventHandler> mEventHandler;
    };
}

#endif // BEASTNODE_MAIN_SERVER_LISTENER_H_
