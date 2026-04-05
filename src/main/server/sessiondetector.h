#ifndef BEASTNODE_MAIN_SERVER_SESSIONDETECTOR_H_
#define BEASTNODE_MAIN_SERVER_SESSIONDETECTOR_H_

#include "http/sslhttpsession.h"
#include "http/nosslhttpsession.h"

namespace beastnode
{
    class SessionDetector
        : public std::enable_shared_from_this<SessionDetector>
    {
    public:
#if BEASTNODE_ENABLE_SSL
        SessionDetector(
            tcp::socket&& _socket,
            ssl::context& _context,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : mStream(std::move(_socket)),
              mContext(_context),
              mSharedState(_sharedState),
              mEventHandler(_eventHandler) {
        }
#else
        SessionDetector(
            tcp::socket&& _socket,
            const std::shared_ptr<SharedState> _sharedState,
            const std::shared_ptr<EventHandler> _eventHandler
        )
            : mStream(std::move(_socket)),
              mSharedState(_sharedState),
              mEventHandler(_eventHandler) {
        }
#endif

        /**
         * @brief
         *  Launch the detector
         *  We need to be executing within a strand to perform async operations
         *  on the I/O objects in this session. Although not strictly necessary
         *  for single-threaded contexts, this example code is written to be
         *  thread-safe by default.
         */
        void run() {
            net::dispatch(
                mStream.get_executor(),
                beast::bind_front_handler(&SessionDetector::onRun, this->shared_from_this())
            );
        }

        void onRun() {
#if BEASTNODE_ENABLE_SSL
            // Set the timeout.
            mStream.expires_after(std::chrono::seconds(30));

            beast::async_detect_ssl(
                mStream,
                mBuffer,
                beast::bind_front_handler(&SessionDetector::onDetect, this->shared_from_this())
            );
#else
            if (!mSharedState->onlySslWebSocketHandshakes) {
                std::make_shared<http::NoSslHttpSession>(
                    std::move(mStream),
                    beast::flat_buffer{},
                    mSharedState,
                    mEventHandler
                )->run();
            }
#endif
        }

#if BEASTNODE_ENABLE_SSL
        void onDetect(beast::error_code _errorCode, bool _result) {
            if (_errorCode) {
                return util::debug(_errorCode, "detect");
            }

            if (_result) {
                // Launch SSL session.
                std::make_shared<http::SslHttpSession>(
                    std::move(mStream),
                    mContext,
                    std::move(mBuffer),
                    mSharedState,
                    mEventHandler
                )->run();

                return;
            }

            // Launch plain session.
            if (!mSharedState->onlySslWebSocketHandshakes) {
                std::make_shared<http::NoSslHttpSession>(
                    std::move(mStream),
                    std::move(mBuffer),
                    mSharedState,
                    mEventHandler
                )->run();
            }
        }
#endif

    private:
        beast::tcp_stream mStream;
#if BEASTNODE_ENABLE_SSL
        ssl::context& mContext;
        beast::flat_buffer mBuffer;
#endif
        std::shared_ptr<SharedState> mSharedState;
        std::shared_ptr<EventHandler> mEventHandler;
    };
}

#endif // BEASTNODE_MAIN_SERVER_SESSIONDETECTOR_H_
