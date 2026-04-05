#ifndef BEASTNODE_MAIN_SERVER_BEASTNODESERVER_H_
#define BEASTNODE_MAIN_SERVER_BEASTNODESERVER_H_

#include "listener.h"
#include "util/timer.h"
#include "util/macroutil.h"
#include "main/server/eventhandler.h"
#include <memory>
#include <stdexcept>
#include <thread>

namespace beastnode
{
    class BeastNodeServer
    {
    public:
        BeastNodeServer(const std::string& _host, const unsigned short _port)
            : mHost(_host),
              mPort(_port),
              mSsl(BEASTNODE_ENABLE_SSL),
              mWorkerThreads(std::thread::hardware_concurrency()),
              mHttpSharedState(std::make_shared<SharedState>()),
              mEventHandler(std::make_shared<EventHandler>()) {
        }

        ~BeastNodeServer() {
            stop();
        }

        std::string url() const {
            return mHost + ":" + std::to_string(mPort);
        }

        std::string host() const {
            return mHost;
        }

        unsigned short port() const {
            return mPort;
        }

        bool ssl() const {
            return mSsl;
        }

        EventHandler* eventHandler() {
            return mEventHandler.get();
        }

        void run() {
            mWorkerThreads = mWorkerThreads > 1
                ? mWorkerThreads
                : 2;

            // The io_context is required for all I/O.
            mIOContext = std::make_shared<net::io_context>(mWorkerThreads);

#if BEASTNODE_ENABLE_SSL
            // The SSL context is required, and holds certificates.
            ssl::context ctx{ssl::context::tlsv12};
            configureSslContext(ctx);
#endif

            // Create and launch a listening port.
#if BEASTNODE_ENABLE_SSL
            mListener = std::make_shared<Listener>(
                *mIOContext,
                ctx,
                mHttpSharedState,
                mEventHandler
            );
#else
            mListener = std::make_shared<Listener>(
                *mIOContext,
                mHttpSharedState,
                mEventHandler
            );
#endif

            mListener->run(tcp::endpoint{ net::ip::make_address(mHost), mPort });

            // Capture SIGINT and SIGTERM to perform a clean shutdown.
            net::signal_set signals(*mIOContext, SIGINT, SIGTERM);
            signals.async_wait([this](beast::error_code const&, int) {
                /* Stop the `io_context`. This will cause `run()`
                 * to return immediately, eventually destroying the
                 * `io_context` and all of the sockets in it.
                 */
                requestStop();
            });

            // Run the I/O service on the requested number of threads.
            mThreads.reserve(mWorkerThreads);

            for(auto i = mWorkerThreads - 1; i > 0; --i) {
                mThreads.emplace_back([this] {
                    mIOContext->run();
                });
            }

            mIOContext->run();

            /* (If we get here, it means we got a SIGINT or SIGTERM).
             * Block until all the threads exit.
             */
            joinThreads();
            mListener.reset();
            mIOContext.reset();
        }

        void stop() {
            requestStop();
        }

        void loadCertificates(const std::string& _path) {
#if !BEASTNODE_ENABLE_SSL
            UNUSED(_path);
#else
            loadCertificates(_path, _path);
#endif
        }

        void loadCertificates(const std::string& _certificateChainPath,
            const std::string& _privateKeyPath,
            const std::string& _tmpDhPath = "") {
#if !BEASTNODE_ENABLE_SSL
            UNUSED(_certificateChainPath);
            UNUSED(_privateKeyPath);
            UNUSED(_tmpDhPath);
#else
            mCertificateChainPath = _certificateChainPath;
            mPrivateKeyPath = _privateKeyPath;
            mTmpDhPath = _tmpDhPath;
#endif
        }

    protected:
        int workerThreads() const {
            return mWorkerThreads;
        }

        void setWorkerThreads(const int _threadsNum) {
            if (_threadsNum > 1) {
                this->mWorkerThreads = _threadsNum;
            }
        }

    private:
        void requestStop() {
            if (mListener) {
                mListener->stop();
            }

            if (mIOContext) {
                mIOContext->stop();
            }
        }

        void joinThreads() {
            for(auto& thread : mThreads) {
                if (thread.joinable()) {
                    thread.join();
                }
            }

            mThreads.clear();
        }

#if BEASTNODE_ENABLE_SSL
        void configureSslContext(ssl::context& _context) const {
            if (mCertificateChainPath.empty() || mPrivateKeyPath.empty()) {
                throw std::logic_error(
                    "SSL is enabled but certificate files are not configured. Call loadCertificates() before run()."
                );
            }

            beast::error_code errorCode;

            _context.set_options(
                ssl::context::default_workarounds |
                ssl::context::no_sslv2 |
                ssl::context::no_sslv3 |
                ssl::context::single_dh_use,
                errorCode
            );
            if (errorCode) {
                throw std::runtime_error("Failed to configure SSL context options: " + errorCode.message());
            }

            _context.use_certificate_chain_file(mCertificateChainPath, errorCode);
            if (errorCode) {
                throw std::runtime_error("Failed to load SSL certificate chain: " + errorCode.message());
            }

            _context.use_private_key_file(mPrivateKeyPath, ssl::context::file_format::pem, errorCode);
            if (errorCode) {
                throw std::runtime_error("Failed to load SSL private key: " + errorCode.message());
            }

            if (!mTmpDhPath.empty()) {
                _context.use_tmp_dh_file(mTmpDhPath, errorCode);
                if (errorCode) {
                    throw std::runtime_error("Failed to load SSL Diffie-Hellman parameters: " + errorCode.message());
                }
            }
        }
#endif

        const std::string mHost;
        const unsigned short mPort;
        bool mSsl;
        std::string mCertificateChainPath;
        std::string mPrivateKeyPath;
        std::string mTmpDhPath;

        int mWorkerThreads;
        std::vector<std::thread> mThreads;
        std::shared_ptr<net::io_context> mIOContext;
        std::shared_ptr<Listener> mListener;
        std::shared_ptr<SharedState> mHttpSharedState;
        std::shared_ptr<EventHandler> mEventHandler;
    };
}

#endif // BEASTNODE_MAIN_SERVER_BEASTNODESERVER_H_
