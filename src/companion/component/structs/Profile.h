#pragma once

#include <optional>
#include <string>
#include <vector>

namespace companion {

/**
 * @brief Parsed texture property of the `minecraft:profile` component.
 */
struct ProfileProperty {
    std::string                mName;
    std::string                mValue;
    std::optional<std::string> mSignature;
};

/**
 * @brief Parsed and validated state of the `minecraft:profile` component.
 */
struct Profile {
    std::optional<std::string>   mName;
    std::optional<std::string>   mId;
    std::vector<ProfileProperty> mProperties;
    std::optional<std::string>   mModel;
    bool                         mSync = true;

    bool hasPlayerReference() const { return mProperties.empty() && mName.has_value() != mId.has_value(); }

    bool isDynamic() const { return mSync && hasPlayerReference(); }
};

} // namespace companion
