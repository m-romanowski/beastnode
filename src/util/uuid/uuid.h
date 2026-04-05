#ifndef BEASTNODE_UTIL_UUID_UUID_H_
#define BEASTNODE_UTIL_UUID_UUID_H_

#include "types.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <cassert>

namespace beastnode::util::uuid
{
    /** UUID generator (rfc 4122).
     *
     * Supported UUID versions:
     *  - version 4 (random)
     *
     * RFC 4122 Section 3 requires that the characters be generated in lower case,
     * while being case-insensitive on input.
     *
     * Full specification: https://tools.ietf.org/html/rfc4122
     */
    class UUID
    {
    public:
        explicit UUID() {
            nil();
        }

        /** Creates a nil (empty) uuid.
         *
         * @return { uuid_t } - byte array of uuid
         */
        uuid_t nil() {
            for(auto& byte : mBytes)
                byte = 0;

            return mBytes;
        }

        /** Generates uuid version 4.
         *
         * The version 4 UUID is meant for generating UUIDs from truly-random or
         * pseudo-random numbers. The probability to find a duplicate within 103 trillion
         * version-4 UUIDs is one in a billion.
         */
        uuid_t v4() {
            std::random_device rd;
            std::uniform_int_distribution<uint64_t> distribution(0, (uint64_t)(~0));

            for(auto& byte : mBytes)
                byte = distribution(rd);

            // See RFC 4122 for details.
            // Version 4
            mBytes[6] = (mBytes[6] & 0x0f) | 0x40;

            // Variant 10
            mBytes[8] = (mBytes[8] & 0x3f) | 0x80;

            return mBytes;
        }

        /** UUID as formated string.
         *
         * @return { uuid_str_t } - uuid as string
         */
        uuid_str_t toString() const {
            return toStringFormat(mBytes);
        }

        /** UUID as formated string.
         *
         * @param { uuid_t } - uuid byte array
         * @return { uuid_str_t } - uuid as string
         */
        static uuid_str_t toString(const uuid_t _uuid) {
            return toStringFormat(_uuid);
        }

        friend std::ostream& operator<<(std::ostream& _ostream, const UUID& _uuid) {
            return _ostream << _uuid.toString();
        }

        private:
        /** Converts uuid byte array to string representation.
         *
         * Format: xxxxxxxx-xxxx-Mxxx-Nxxx-xxxxxxxxxxxx
         * where:
         *  M - UUID version
         *  N - UUID variant
         *
         * @param { uuid_t } _uuid - uuid byte array
         * @return { uuid_str_t } - uuid as string representation
         */
        static uuid_str_t toStringFormat(const uuid_t _uuid) {
            assert(_uuid.size() == 16);

            std::stringstream ss;
            ss << std::hex << std::nouppercase<< std::setfill('0');

            ss << std::setw(2) << static_cast<int>(_uuid[0]);
            ss << std::setw(2) << static_cast<int>(_uuid[1]);
            ss << std::setw(2) << static_cast<int>(_uuid[2]);
            ss << std::setw(2) << static_cast<int>(_uuid[3]);
            ss << '-';
            ss << std::setw(2) << static_cast<int>(_uuid[4]);
            ss << std::setw(2) << static_cast<int>(_uuid[5]);
            ss << '-';
            ss << std::setw(2) << static_cast<int>(_uuid[6]);
            ss << std::setw(2) << static_cast<int>(_uuid[7]);
            ss << '-';
            ss << std::setw(2) << static_cast<int>(_uuid[8]);
            ss << std::setw(2) << static_cast<int>(_uuid[9]);
            ss << '-';
            ss << std::setw(2) << static_cast<int>(_uuid[10]);
            ss << std::setw(2) << static_cast<int>(_uuid[11]);
            ss << std::setw(2) << static_cast<int>(_uuid[12]);
            ss << std::setw(2) << static_cast<int>(_uuid[13]);
            ss << std::setw(2) << static_cast<int>(_uuid[14]);
            ss << std::setw(2) << static_cast<int>(_uuid[15]);

            return ss.str();
        }

        uuid_t mBytes;
    };
}

#endif // BEASTNODE_UTIL_UUID_UUID_H_
