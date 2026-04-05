#ifndef BEASTNODE_UTIL_URLPARSER_H_
#define BEASTNODE_UTIL_URLPARSER_H_

#include <string>

namespace beastnode::util
{
    /** Basic url parser.
     */
    class UrlParser
    {
    public:
        enum class Protocol
        {
            unknown = -1,
            ftp, // FTP
            http, // WWW
            https, // WWW with SSL
            telnet, // Telnet
            nntp, // Usenet
            wais, // WAIS
            gopher, // Gopher
            news, // Usenet
            mailto, // E-mail
            file, // Local file
            jid, // Jabber / XMPP
            ws, // Websocket
            wss // Websocket with SSL
        };

        explicit UrlParser(const std::string& _url)
            : mPort(0) {
            parse(_url);
        }

        // Getters
        Protocol protocol() const {
            return mProtocol;
        }

        std::string protocolAsString() const {
            return protocolToString(mProtocol);
        }

        std::string login() const {
            return mLogin;
        }

        std::string password() const {
            return mPassword;
        }

        std::string host() const {
            return mHost;
        }

        unsigned short port() const {
            return mPort;
        }

        std::string path() const {
            return mPath;
        }

        std::string query() const {
            return mQuery;
        }

        /**
         * @brief Subtract query value from the available queries.
         *
         * @param { std::string } _queryName - query key value to find
         * @return { std::string } - query key value
         */
        std::string queryByName(std::string _queryName) const {
            if (!mQuery.empty()) {
                if (_queryName.find("=") == std::string::npos) {
                    _queryName.append("=");
                }

                size_t startQuery = mQuery.find(_queryName);
                if (startQuery != std::string::npos) {
                    std::string value;
                    std::string substr = mQuery.substr(startQuery + _queryName.length());

                    std::string::const_iterator it = substr.begin();
                    while(it != substr.end() && *it != '&') {
                        value += *it;
                        it++;
                    }

                    return value;
                }
            }

            return "";
        }

    private:
        /** Converts string to UrlParser::Protocol type.
         *
         * @param { std::string }  _protocol - protocol type as string
         * @return { enum UrlParser::Protocol } - protocol type as enum
         */
        Protocol protocolFromString(const std::string& _protocol) const {
            if (_protocol.compare("ftp") == 0) return Protocol::ftp;
            if (_protocol.compare("http") == 0) return Protocol::http;
            if (_protocol.compare("https") == 0) return Protocol::https;
            if (_protocol.compare("telnet") == 0) return Protocol::telnet;
            if (_protocol.compare("nntp") == 0) return Protocol::nntp;
            if (_protocol.compare("wais") == 0) return Protocol::wais;
            if (_protocol.compare("gopher") == 0) return Protocol::gopher;
            if (_protocol.compare("news") == 0) return Protocol::news;
            if (_protocol.compare("mailto") == 0) return Protocol::mailto;
            if (_protocol.compare("file") == 0) return Protocol::file;
            if (_protocol.compare("jid") == 0) return Protocol::jid;
            if (_protocol.compare("ws") == 0) return Protocol::ws;
            if (_protocol.compare("wss") == 0) return Protocol::wss;
            else return Protocol::unknown;
        }

        /**
         * @brief Converts UrlParser::Protocol type to string representation.
         *
         * @param { enum UrlParser::Protocol } _protocol - protocol type as enum
         * @return { std::string } - protocol type as string
         */
        std::string protocolToString(Protocol _protocol) const {
            switch(_protocol) {
                case Protocol::ftp: return "ftp";
                case Protocol::http: return "http";
                case Protocol::https: return "https";
                case Protocol::telnet: return "telnet";
                case Protocol::nntp: return "nntp";
                case Protocol::wais: return "wais";
                case Protocol::gopher: return "gopher";
                case Protocol::news: return "news";
                case Protocol::mailto: return "mailto";
                case Protocol::file: return "file";
                case Protocol::jid: return "jid";
                case Protocol::ws: return "ws";
                case Protocol::wss: return "wss";
                case Protocol::unknown:
                default:
                    return "unknown";
            }
        }

        /**
         * @brief URL parsing.
         *
         * Search for:
         *  - queries, e.g. localhost:8080?query1=value1&query2=value2...
         *  - protocol, e.g. https (see UrlParser::Protocol for details)
         *  - login (and password), e.g. usr:pass@localhost
         *  - host (domain, ip address), e.g. localhost
         *  - port, e.g. localhost:8080
         *  - path, e.g. localhost:8080/home/index.html
         *
         * @param { std::string } _url - url for parsing
         */
        void parse(const std::string& _url) {
            std::string newUrl = _url;

            // Query
            size_t foundQuery = _url.find_first_of("?");
            if (foundQuery != std::string::npos) {
                mQuery = _url.substr(foundQuery + 1, _url.length());

                // Remove query part
                newUrl = _url.substr(0, foundQuery);
            }

            // Protocol
            size_t foundProtocol = newUrl.find_first_of(":");
            if (foundProtocol != std::string::npos) {
                // Check protocol
                if (Protocol protocol = protocolFromString(newUrl.substr(0, foundProtocol));
                    protocol != Protocol::unknown) {
                    mProtocol = protocol;

                    // Remove protocol part
                    newUrl = newUrl.substr(foundProtocol + 3);
                }
            }

            // Login and password
            size_t foundLogin = newUrl.find_first_of("@");
            if (foundLogin != std::string::npos) {
                std::string loginAndPassword = newUrl.substr(0, foundLogin);

                size_t foundPassword = loginAndPassword.find_first_of(":");
                if (foundPassword != std::string::npos) {
                    mLogin = loginAndPassword.substr(0, foundPassword);
                    mPassword = loginAndPassword.substr(foundPassword + 1, foundLogin);
                } else {
                    mLogin = loginAndPassword;
                };

                // Remove login and password part.
                newUrl = newUrl.substr(foundLogin + 1);
            }

            // Host
            size_t foundHost = newUrl.find_first_of(":");
            mHost = newUrl.substr(0, foundHost);

            // Path
            size_t foundPath = newUrl.find_first_of("/");
            if (foundPath != std::string::npos) {
                mPath = newUrl.substr(foundPath);
            }

            // Port
            if (foundHost != std::string::npos) {
                if (foundPath != std::string::npos) {
                    mPort = std::stoi(newUrl.substr(foundHost + 1, foundPath - foundHost - 1));
                } else {
                    mPort =  std::stoi(newUrl.substr(foundHost + 1));
                }
            }
        }

        // Url components
        Protocol mProtocol;
        std::string mLogin;
        std::string mPassword;
        std::string mHost;
        unsigned short mPort;
        std::string mPath;
        std::string mQuery;
    };
}

#endif // NODEBEATS_UTIL_URLPARSER_H_
