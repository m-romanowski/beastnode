#ifndef BEASTNODE_MAIN_CLIENT_BEASTNODEHTTPCLIENT_H_
#define BEASTNODE_MAIN_CLIENT_BEASTNODEHTTPCLIENT_H_

#include <utility>
#include <map>
#include <string>
#include <vector>

namespace beastnode
{
    class BeastNodeHttpClient
    {
    public:
        using RequestHeaders = std::map<std::string, std::string>;
        using ResponseHeader = std::pair<std::string, std::string>;
        using ResponseHeaders = std::vector<ResponseHeader>;

        struct Response
        {
            unsigned status;
            std::string body;
            ResponseHeaders headers;
        };

        BeastNodeHttpClient(const std::string& _host, const unsigned short _port)
            : mHost(_host),
              mPort(_port),
              mSsl(false),
              mVerifyPeer(true),
              mCaCertificatePath() {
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

        void enableSsl(const bool _enabled = true) {
            mSsl = _enabled;
        }

        void setVerifyPeer(const bool _verifyPeer) {
            mVerifyPeer = _verifyPeer;
        }

        void loadCaCertificates(const std::string& _certificatePath) {
            mCaCertificatePath = _certificatePath;
        }

        Response request(
            const std::string& _method,
            const std::string& _target,
            const std::string& _body = "",
            const RequestHeaders& _headers = {}
        );
        Response get(const std::string& _target, const RequestHeaders& _headers = {});
        Response post(const std::string& _target, const std::string& _body, const RequestHeaders& _headers = {});
        Response put(const std::string& _target, const std::string& _body, const RequestHeaders& _headers = {});
        Response patch(const std::string& _target, const std::string& _body, const RequestHeaders& _headers = {});
        Response del(const std::string& _target, const RequestHeaders& _headers = {});

    private:
        const std::string mHost;
        const unsigned short mPort;
        bool mSsl;
        bool mVerifyPeer;
        std::string mCaCertificatePath;
    };
}

#endif // BEASTNODE_MAIN_CLIENT_BEASTNODEHTTPCLIENT_H_
