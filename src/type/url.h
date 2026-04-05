#ifndef BEASTNODE_TYPE_URL_H_
#define BEASTNODE_TYPE_URL_H_

#include "util/urlparser.h"
#include "util/macroutil.h"
#include <optional>

namespace beastnode
{
    class Url
    {
        using Protocol = util::UrlParser::Protocol;

    public:
        Url(const std::string& _url)
            : mUrlParser(_url),
              mUrl(_url) {
        }

        // Getters
        Url::Protocol protocol() const {
            return mUrlParser.protocol();
        }

        std::string protocolAsString() const {
            return mUrlParser.protocolAsString();
        }

        std::string login() const {
            return mUrlParser.login();
        }

        std::string password() const {
            return mUrlParser.password();
        }

        std::string host() const {
            return mUrlParser.host();
        }

        unsigned short port() const {
            return mUrlParser.port();
        }

        std::string path() const {
            return mUrlParser.path();
        }

        std::string query() const {
            return mUrlParser.query();
        }

        void setUrl(const std::string& _url) {
            UNUSED(_url);
        }

        void setProtocol(const Protocol _protocol) {
            UNUSED(_protocol);
        }

        void setProtocol(const std::string& _protocol) {
            UNUSED(_protocol);
        }

        void setLogin(const std::string& _login) {
            UNUSED(_login);
        }

        void setPassword(const std::string& _password) {
            UNUSED(_password);
        }

        void setHost(const std::string _host) {
            UNUSED(_host);
        }

        void setPort(unsigned short _port) {
            UNUSED(_port);
        }

        void setPath(const std::string& _path) {
            UNUSED(_path);
        }

        void setQueries(const std::string& _queries) {
            UNUSED(_queries);
        }

        bool hasProtocol() const {
            return true;
        }

        bool hasLogin() const {
            return true;
        }

        bool hasPassword() const {
            return true;
        }

        bool hasHost() const {
            return true;
        }

        bool hasPort() const {
            return true;
        }

        bool hasPath() const {
            return true;
        }

        bool hasQueries() const {
            return true;
        }

        std::optional<std::string> queryByToken(const std::string& _token) {
            UNUSED(_token);
            return std::nullopt;
        }

        std::string toString() const {
            return "";
        }

    private:
        void parseUrl();

        util::UrlParser mUrlParser;
        const std::string mUrl;
        Protocol mProtocol;
        std::string mProtocolAsString();
    };
}

#endif // BEASTNODE_TYPE_URL_H_
