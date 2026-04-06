#ifndef BEASTNODE_MAIN_CLIENT_WEBSOCKETCLIENT_H_
#define BEASTNODE_MAIN_CLIENT_WEBSOCKETCLIENT_H_

#include "type/typedef.h"

#include <memory>
#include <string>

namespace beastnode
{
    class WebSocketClient
    {
    public:
        class ScopedConnection
        {
        public:
            ScopedConnection(WebSocketClient& _client, const std::string& _target)
                : mClient(_client) {
                mClient.connect(_target);
            }

            ~ScopedConnection() {
                mClient.closeNoexcept();
            }

            ScopedConnection(const ScopedConnection&) = delete;
            ScopedConnection& operator=(const ScopedConnection&) = delete;

        private:
            WebSocketClient& mClient;
        };

        WebSocketClient(const std::string& _host, const unsigned short _port);
        ~WebSocketClient();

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

        void enableSsl(const bool _enabled = true) {
            mSsl = _enabled;
        }

        void setVerifyPeer(const bool _verifyPeer) {
            mVerifyPeer = _verifyPeer;
        }

        void loadCaCertificates(const std::string& _certificatePath) {
            mCaCertificatePath = _certificatePath;
        }

        bool connected() const {
            return mConnected;
        }

        void connect(const std::string& _target);
        void send(const std::string& _message);
        void send(const qbytearray_t& _message);
        std::string receive();
        qbytearray_t receiveBinary();
        void close();
        ScopedConnection scopedConnect(const std::string& _target);

    private:
        void closeNoexcept() noexcept;

        const std::string mHost;
        const unsigned short mPort;
        bool mSsl;
        bool mVerifyPeer;
        bool mConnected;
        std::string mCaCertificatePath;
        class State;
        std::unique_ptr<State> mState;
    };
}

#endif // BEASTNODE_MAIN_CLIENT_WEBSOCKETCLIENT_H_
