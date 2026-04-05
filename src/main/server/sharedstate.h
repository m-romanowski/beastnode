#ifndef BEASTNODE_MAIN_SERVER_SHAREDSTATE_H_
#define BEASTNODE_MAIN_SERVER_SHAREDSTATE_H_

#include <string>

namespace beastnode
{
    class SharedState
    {
    public:
        const std::string docRoot = ".";
        const bool onlySslWebSocketHandshakes = false;
        const std::uint64_t httpTimeout = 30; // sec
        const std::uint64_t httpBodyLimit = 1000; // bytes
    };
}

#endif // BEASTNODE_MAIN_SERVER_SHAREDSTATE_H_
