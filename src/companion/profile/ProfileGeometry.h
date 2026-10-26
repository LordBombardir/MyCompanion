#pragma once

#include <mc/deps/json/Value.h>

#include <optional>
#include <string>
#include <string_view>

namespace companion {

// A self-contained geometry pack containing only the head and its descendants.
// Geometry remains server-owned; clients receive this data with the skin pixels.

class ProfileGeometry final {
public:
    static constexpr size_t kMaxBytes = 512 * 1024;
    static constexpr size_t kMaxBones = 128;

    static std::optional<std::string>
    extract(Json::Value const& source, std::string_view identifier, bool completeBase = true);

    static std::optional<Json::Value> read(std::string_view data, bool completeBase = true);
};

} // namespace companion
