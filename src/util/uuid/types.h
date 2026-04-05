#ifndef BEASTNODE_UTIL_UUID_TYPES_H_
#define BEASTNODE_UTIL_UUID_TYPES_H_

#include <string>
#include <array>

namespace beastnode::util::uuid
{
    typedef std::array<uint8_t, 16> uuid_t;
    typedef std::string uuid_str_t;
}

#endif // BEASTNODE_UTIL_UUID_TYPES_H_
