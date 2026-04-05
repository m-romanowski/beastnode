#ifndef BEASTNODE_MAIN_COMMON_HTTPREQUESTMETHODS_H_
#define BEASTNODE_MAIN_COMMON_HTTPREQUESTMETHODS_H_

namespace beastnode
{
    enum class HttpRequestMethod
    {
        UNDEFINED = -1,
        GET,
        HEAD,
        POST,
        PUT,
        DELETE,
        CONNECT,
        OPTIONS,
        TRACE,
        PATCH
    };
}

#endif // BEASTNODE_MAIN_COMMON_HTTPREQUESTMETHODS_H_
