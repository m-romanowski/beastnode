#ifndef BEASTNODE_MAIN_COMMON_HTTPREQUEST_H_
#define BEASTNODE_MAIN_COMMON_HTTPREQUEST_H_

#include "httprequestheader.h"
#include <memory>

namespace beastnode
{
    class HttpRequest
    {
    public:
        HttpRequest() {}

        std::string target() const {
            return std::any_cast<std::string>(mHttpHeader.value("Target"));
        }

        HttpRequestMethod method() const {
            return mHttpHeader.httpRequestFromString(methodAsString());
        }

        std::string methodAsString() const {
            return std::any_cast<std::string>(mHttpHeader.value("Method"));
        }

        unsigned version() const {
            return std::any_cast<unsigned>(mHttpHeader.value("Version"));
        }

        bool keepAlive() const {
            return std::any_cast<bool>(mHttpHeader.value("KeepAlive"));
        }

        bool isUpgrade() const {
            return std::any_cast<bool>(mHttpHeader.value("Upgrade"));
        }

        std::string body() const {
            return std::any_cast<std::string>(mHttpHeader.value("Body"));
        }

        std::any headerValueByKey(const std::string& _headerKey) {
            return this->mHttpHeader.value(_headerKey);
        }

        std::map<std::string, std::any> header() const {
            return mHttpHeader.header();
        }

        void setHeader(HttpRequestHeader _header) {
            this->mHttpHeader = _header;
        }

        void addHeaderItem(const std::string& _headerKey, const std::any _value) {
            this->mHttpHeader.addItem(_headerKey, _value);
        }

    private:
        HttpRequestHeader mHttpHeader;
    };

    typedef HttpRequest request_t;
    typedef std::shared_ptr<HttpRequest> request_ptr_t;
}

#endif // BEASTNODE_MAIN_COMMON_HTTPREQUEST_H_
