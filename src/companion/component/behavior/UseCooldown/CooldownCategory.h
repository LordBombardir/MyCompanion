#pragma once

#include <string>
#include <string_view>

namespace companion {

inline std::string qualifyCooldownCategory(std::string_view category) {
    if (category.empty() || category.find(':') != std::string_view::npos) {
        return std::string(category);
    }

    return "minecraft:" + std::string(category);
}

} // namespace companion
