#ifndef BEASTNODE_UTIL_UTILS_H_
#define BEASTNODE_UTIL_UTILS_H_

#include "type/typedef.h"
#include "util/macroutil.h"
#include "main/server/beast.h"
#include "main/common/httprequestmethods.h"
#include <iostream>

namespace beastnode::util
{
    // Report a failure
    inline void debug(beast::error_code _errorCode, char const* _what) {
        /* ssl::error::stream_truncated, also known as an SSL "short read",
         * indicates the peer closed the connection without performing the
         * required closing handshake (for example, Google does this to
         * improve performance). Generally this can be a security issue,
         * but if your communication protocol is self-terminated (as
         * it is with both HTTP and WebSocket) then you may simply
         * ignore the lack of close_notify.
         *
         * https://github.com/boostorg/beast/issues/38
         *
         * https://security.stackexchange.com/questions/91435/how-to-handle-a-malicious-ssl-tls-shutdown
         *
         * When a short read would cut off the end of an HTTP message,
         * Beast returns the error beast::http::error::partial_message.
         * Therefore, if we see a short read here, it has occurred
         * after the message has been completed, so it is safe to ignore it.
         */

#if BEASTNODE_ENABLE_SSL
        if (_errorCode == net::ssl::error::stream_truncated) {
            return;
        }
#endif

        std::cerr << _what << ": " << _errorCode.message() << std::endl;
    }

    inline std::string bufferToString(const beast::flat_buffer& _buffer) {
        return boost::beast::buffers_to_string(_buffer.data());
    }

    inline qbytearray_t bufferToByteArray(const beast::flat_buffer& _buffer) {
        qbytearray_t output;
        const auto text = boost::beast::buffers_to_string(_buffer.data());
        output.assign(text.begin(), text.end());

        return output;
    }

    // Return a reasonable mime type based on the extension of a file.
    inline beast::string_view mimeType(beast::string_view _path) {
        using beast::iequals;
        const auto ext = [&_path]
        {
            auto const pos = _path.rfind(".");
            if (pos == beast::string_view::npos) {
                return beast::string_view{};
            }

            return _path.substr(pos);
        }();

        if (iequals(ext, ".htm"))  return "text/html";
        if (iequals(ext, ".html")) return "text/html";
        if (iequals(ext, ".php"))  return "text/html";
        if (iequals(ext, ".css"))  return "text/css";
        if (iequals(ext, ".txt"))  return "text/plain";
        if (iequals(ext, ".js"))   return "application/javascript";
        if (iequals(ext, ".json")) return "application/json";
        if (iequals(ext, ".xml"))  return "application/xml";
        if (iequals(ext, ".swf"))  return "application/x-shockwave-flash";
        if (iequals(ext, ".flv"))  return "video/x-flv";
        if (iequals(ext, ".png"))  return "image/png";
        if (iequals(ext, ".jpe"))  return "image/jpeg";
        if (iequals(ext, ".jpeg")) return "image/jpeg";
        if (iequals(ext, ".jpg"))  return "image/jpeg";
        if (iequals(ext, ".gif"))  return "image/gif";
        if (iequals(ext, ".bmp"))  return "image/bmp";
        if (iequals(ext, ".ico"))  return "image/vnd.microsoft.icon";
        if (iequals(ext, ".tiff")) return "image/tiff";
        if (iequals(ext, ".tif"))  return "image/tiff";
        if (iequals(ext, ".svg"))  return "image/svg+xml";
        if (iequals(ext, ".svgz")) return "image/svg+xml";

        return "application/text";
    }

    // Append an HTTP rel-path to a local filesystem path.
    // The returned path is normalized for the platform.
    inline std::string pathCat(std::string_view _base, beast::string_view _path) {
        if (_base.empty()) {
            return std::string(_path);
        }

        std::string result(_base);

        #ifdef BOOST_MSVC
            char constexpr pathSeparator = '\\';

            if (result.back() == pathSeparator) {
                result.resize(result.size() - 1);
            }

            result.append(_path.data(), _path.size());

            for (auto& c : result) {
                if (c == '/') {
                    c = pathSeparator;
                }
            }
        #else
            char constexpr pathSeparator = '/';

            if (result.back() == pathSeparator) {
                result.resize(result.size() - 1);
            }

            result.append(_path.data(), _path.size());

        #endif
            return result;
    }

    /* This function produces an HTTP response for the given request. The type of the response
     * object depends on the contents of the request, so the interface requires the caller to
     * pass a generic lambda for receiving the response.
     */
    template <class Body, class Allocator, class Send>
    void handleRequest(
        std::string_view _docRoot,
        beast::http::request<Body, beast::http::basic_fields<Allocator>>&& _request,
        Send&& _send
    ) {
        // Returns a bad request response.
        const auto badRequest =
        [&_request](beast::string_view why) {
            beast::http::response<beast::http::string_body> response{
                beast::http::status::bad_request,
                _request.version()
            };

            response.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            response.set(beast::http::field::content_type, "text/html");
            response.keep_alive(_request.keep_alive());
            response.body() = std::string(why);
            response.prepare_payload();

            return response;
        };

        // Returns a not found response.
        const auto notFound =
        [&_request](beast::string_view target) {
            beast::http::response<beast::http::string_body> response{
                beast::http::status::not_found,
                _request.version()
            };

            response.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            response.set(beast::http::field::content_type, "text/html");
            response.keep_alive(_request.keep_alive());
            response.body() = "The resource '" + std::string(target) + "' was not found.";
            response.prepare_payload();

            return response;
        };

        // Returns a server error response.
        auto const serverError =
        [&_request](beast::string_view what) {
            beast::http::response<beast::http::string_body> response{
                beast::http::status::internal_server_error,
                _request.version()
            };

            response.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            response.set(beast::http::field::content_type, "text/html");
            response.keep_alive(_request.keep_alive());
            response.body() = "An error occurred: '" + std::string(what) + "'";
            response.prepare_payload();

            return response;
        };

        // Make sure we can handle the method.
        if (_request.method() != beast::http::verb::get && _request.method() != beast::http::verb::head) {
            return _send(badRequest("Unknown HTTP-method"));
        }

        // Request path must be absolute and not contain "..".
        if (
            _request.target().empty() ||
            _request.target()[0] != '/' ||
            _request.target().find("..") != beast::string_view::npos
        ) {
            return _send(badRequest("Illegal request-target"));
        }

        // Build the path to the requested file.
        std::string path = pathCat(_docRoot, _request.target());
        if (_request.target().back() == '/') {
            path.append("index.html");
        }

        // Attempt to open the file.
        beast::error_code errorCode;
        beast::http::file_body::value_type body;
        body.open(path.c_str(), beast::file_mode::scan, errorCode);

        // Handle the case where the file doesn't exist.
        if (errorCode == beast::errc::no_such_file_or_directory) {
            return _send(notFound(_request.target()));
        }

        // Handle an unknown error.
        if (errorCode) {
            return _send(serverError(errorCode.message()));
        }

        // Cache the size since we need it after the move.
        const auto size = body.size();

        // Respond to HEAD request.
        if (_request.method() == beast::http::verb::head) {
            beast::http::response<beast::http::empty_body> response{ beast::http::status::ok, _request.version() };

            response.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
            response.set(beast::http::field::content_type, mimeType(path));
            response.content_length(size);
            response.keep_alive(_request.keep_alive());

            return _send(std::move(response));
        }

        // Respond to GET request.
        beast::http::response<beast::http::file_body> response
        {
            std::piecewise_construct,
            std::make_tuple(std::move(body)),
            std::make_tuple(beast::http::status::ok, _request.version())
        };

        response.set(beast::http::field::server, BOOST_BEAST_VERSION_STRING);
        response.set(beast::http::field::content_type, mimeType(path));
        response.content_length(size);
        response.keep_alive(_request.keep_alive());

        return _send(std::move(response));
    }
}

#endif // BEASTNODE_UTIL_UTILS_H_
