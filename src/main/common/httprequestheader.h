#ifndef BEASTNODE_MAIN_COMMON_HTTPREQUESTHEADER_H_
#define BEASTNODE_MAIN_COMMON_HTTPREQUESTHEADER_H_

#include "httprequestmethods.h"
#include <map>
#include <vector>
#include <string>
#include <any>
#include <stdexcept>

namespace beastnode
{
    class HttpRequestHeader
    {
    public:
        HttpRequestHeader() {}

        std::any value(const std::string& _headerKey) const {
            std::map<std::string, std::any>::const_iterator it = this->mHeader.find(_headerKey);
            if (it != this->mHeader.end()) {
                return it->second;
            }

            throw std::invalid_argument("Not found given key");
        }

        std::vector<std::string> keys() const {
            std::vector<std::string> headerKeys;

            std::map<std::string, std::any>::const_iterator it = this->mHeader.begin();
            while(it != this->mHeader.end()) {
                headerKeys.push_back(it->first);
                it++;
            }

            return headerKeys;
        }

        std::map<std::string, std::any> header() const {
            return this->mHeader;
        }

        void addItem(const std::string& _headerKey, const std::any _headerValue) {
            this->mHeader.insert(std::make_pair(_headerKey, _headerValue));
        }

        std::string httpRequestMethodAsString(HttpRequestMethod _httpRequestMethod) const {
            switch(_httpRequestMethod) {
                case HttpRequestMethod::GET: return "GET";
                case HttpRequestMethod::HEAD: return "HEAD";
                case HttpRequestMethod::POST: return "POST";
                case HttpRequestMethod::PUT: return "PUT";
                case HttpRequestMethod::DELETE: return "DELETE";
                case HttpRequestMethod::CONNECT: return "CONNECT";
                case HttpRequestMethod::OPTIONS: return "OPTIONS";
                case HttpRequestMethod::TRACE: return "TRACE";
                case HttpRequestMethod::PATCH: return "PATCH";
                case HttpRequestMethod::UNDEFINED:
                default: return "UNDEFINED";
            }
        }

        HttpRequestMethod httpRequestFromString(const std::string& _httpRequestName) const {
            if (_httpRequestName.compare("GET") == 0) {
                return HttpRequestMethod::GET;
            } else if (_httpRequestName.compare("HEAD") == 0) {
                return HttpRequestMethod::HEAD;
            } else if (_httpRequestName.compare("POST") == 0) {
                return HttpRequestMethod::POST;
            } else if (_httpRequestName.compare("PUT") == 0) {
                return HttpRequestMethod::PUT;
            } else if (_httpRequestName.compare("DELETE") == 0) {
                return HttpRequestMethod::DELETE;
            } else if (_httpRequestName.compare("CONNECT") == 0) {
                return HttpRequestMethod::CONNECT;
            } else if (_httpRequestName.compare("OPTIONS") == 0) {
                return HttpRequestMethod::OPTIONS;
            } else if (_httpRequestName.compare("TRACE") == 0) {
                return HttpRequestMethod::TRACE;
            } else if (_httpRequestName.compare("PATCH") == 0) {
                return HttpRequestMethod::PATCH;
            } else {
                return HttpRequestMethod::UNDEFINED;
            }
        }

    private:
        std::map<std::string, std::any> mHeader;
    };
}

#endif // BEASTNODE_MAIN_COMMON_HTTPREQUESTHEADER_H_
