#ifndef BEASTNODE_UTIL_STATIC_H_
#define BEASTNODE_UTIL_STATIC_H_

#include "extern/json.hpp"
#include "extern/magic_enum.hpp"

namespace beastnode::util
{
    /**
     * @brief Converts enum value to string.
     *
     * @param _enum enum value
     * @return enum as string or std::nullopt if error
     */
    template <typename T>
    static std::optional<std::string> enumToString(T _enum) {
        std::string_view enumStr = magic_enum::enum_name(_enum);
        if (enumStr.size() > 0) {
            return std::string(enumStr.data(), enumStr.size());
        }

        return std::nullopt;
    }

    /**
     * @brief Converts string to enum type.
     *
     * @param  _enumName enum value representation as std::string
     * @return enum value or std::nullopt if error
     */
    template <typename T>
    static std::optional<T> stringToEnum(const std::string& _enumName) {
        auto enumObj = magic_enum::enum_cast<T>(_enumName);
        if (enumObj.has_value()) {
            return { enumObj.value() };
        }

        return std::nullopt;
    }

    /**
     * @brief Returns value from json object by given key.
     *
     * @param _obj json object
     * @param _key json key
     * @return json value by key
     */
    template<typename T>
    static std::optional<T> getAtOptional(const nlohmann::json& _obj, const std::string& _key) try {
        return _obj.at(_key).get<T>();
    } catch(...) {
        return std::nullopt;
    }
}

#endif // BEASTNODE_UTIL_STATIC_H_
