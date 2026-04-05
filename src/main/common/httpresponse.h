#ifndef BEASTNODE_MAIN_COMMON_HTTPRESPONSE_H_
#define BEASTNODE_MAIN_COMMON_HTTPRESPONSE_H_

#include "mimetype.h"
#include "httprequest.h"
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>

namespace beast = boost::beast;

namespace beastnode
{
    class HttpResponse
    {
    public:
        HttpResponse(const std::shared_ptr<HttpRequest> _httpRequest)
            : mWebSocketUpgrade(false),
              mRequest(_httpRequest) {
        }

        beast::http::response<beast::http::string_body> dispatch() const {
            return this->mResponseObject;
        }

        bool shouldMakeWebSocketSessionUpgrade() {
            return mWebSocketUpgrade;
        }

        void makeBadRequestResponse(const std::string& _reason) {
            this->mResponseObject.result(beast::http::status::bad_request);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::HTML));
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = _reason;
            this->mResponseObject.prepare_payload();
        }

        void makeNotFoundResponse(const std::string& _target) {
            this->mResponseObject.result(beast::http::status::not_found);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::HTML));
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = "The resource '" + _target + "' was not found.";
            this->mResponseObject.prepare_payload();
        }

        void makeServerErrorResponse(const std::string& _reason) {
            this->mResponseObject.result(beast::http::status::internal_server_error);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::HTML));
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = "An error occurred: '" + _reason + "'";
            this->mResponseObject.prepare_payload();
        }

        void makeNotImplementedResponse(const std::string& _reason) {
            this->mResponseObject.result(beast::http::status::not_implemented);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::HTML));
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = _reason;
            this->mResponseObject.prepare_payload();
        }

        void makeUnauthorizedResponse(
            const std::string& _reason,
            const std::string& _authenticateHeader = "Basic realm=\"beastnode\""
        ) {
            this->mResponseObject.result(beast::http::status::unauthorized);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::HTML));
            this->mResponseObject.set(beast::http::field::www_authenticate, _authenticateHeader);
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = _reason;
            this->mResponseObject.prepare_payload();
        }

        void makeTextMessageResponse(const std::string& _responseBody) {
            this->mResponseObject.result(beast::http::status::ok);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::HTML));
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = _responseBody;
            this->mResponseObject.prepare_payload();
        }

        void makeJSONMessageResponse(const std::string& _responseBody) {
            this->mResponseObject.result(beast::http::status::ok);
            this->mResponseObject.version(this->mRequest->version());
            this->mResponseObject.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            this->mResponseObject.set(beast::http::field::content_type, mimeTypeAsString(MimeType::JSON));
            this->mResponseObject.keep_alive(this->mRequest->keepAlive());
            this->mResponseObject.body() = _responseBody;
            this->mResponseObject.prepare_payload();
        }

        void makeWebSocketUpgrade() {
            if (this->mRequest->isUpgrade()) {
                mWebSocketUpgrade = true;
            }
        }

        std::string_view mimeTypeAsString(MimeType _mimeType) {
            switch(_mimeType) {
                case MimeType::HTML:
                case MimeType::PHP:
                    return "text/html";
                case MimeType::CSS:
                    return "text/css";
                case MimeType::TXT:
                    return "text/plain";
                case MimeType::JS:
                    return "application/javascript";
                case MimeType::JSON:
                    return "application/json";
                case MimeType::XML:
                    return "application/xml";
                case MimeType::SWF:
                    return "application/x-shockwave-flash";
                case MimeType::FLV:
                    return "video/x-flv";
                case MimeType::PNG:
                    return "image/png";
                case MimeType::JPEG:
                    return "image/jpeg";
                case MimeType::GIF:
                    return "image/gif";
                case MimeType::BMP:
                    return "image/bmp";
                case MimeType::ICO:
                    return "image/vnd.microsoft.icon";
                case MimeType::TIFF:
                    return "image/tiff";
                case MimeType::SVG:
                    return "image/svg+xml";
                default:
                    return "application/text";
            }
        }

        std::string_view mimeTypeByFileExtension(std::string_view _path) {
            using beast::iequals;
            const auto ext = [&_path] {
                auto const pos = _path.rfind(".");
                if (pos == std::string_view::npos) {
                    return std::string_view{};
                }

                return _path.substr(pos);
            }();

            if (ext.compare(".htm") == 0) return "text/html";
            if (ext.compare(".html") == 0) return "text/html";
            if (ext.compare(".php") == 0) return "text/html";
            if (ext.compare(".css") == 0) return "text/css";
            if (ext.compare(".txt") == 0) return "text/plain";
            if (ext.compare(".js") == 0) return "application/javascript";
            if (ext.compare(".json") == 0) return "application/json";
            if (ext.compare(".xml") == 0) return "application/xml";
            if (ext.compare(".swf") == 0) return "application/x-shockwave-flash";
            if (ext.compare(".flv") == 0) return "video/x-flv";
            if (ext.compare(".png") == 0) return "image/png";
            if (ext.compare(".jpe") == 0) return "image/jpeg";
            if (ext.compare(".jpeg") == 0) return "image/jpeg";
            if (ext.compare(".jpg") == 0) return "image/jpeg";
            if (ext.compare(".gif") == 0) return "image/gif";
            if (ext.compare(".bmp") == 0) return "image/bmp";
            if (ext.compare(".ico") == 0) return "image/vnd.microsoft.icon";
            if (ext.compare(".tiff") == 0) return "image/tiff";
            if (ext.compare(".tif") == 0) return "image/tiff";
            if (ext.compare(".svg") == 0) return "image/svg+xml";
            if (ext.compare(".svgz") == 0) return "image/svg+xml";

            return "application/text";
        }

    private:
        bool mWebSocketUpgrade;
        std::shared_ptr<HttpRequest> mRequest;
        beast::http::response<beast::http::string_body> mResponseObject;
    };

    typedef HttpResponse response_t;
    typedef std::shared_ptr<HttpResponse> response_ptr_t;
}

#endif // BEASTNODE_MAIN_COMMON_HTTPRESPONSE_H_
