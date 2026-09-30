#pragma once

#include <string_view>

namespace companion {

// Java resource location ("namespace:path" or "path").
class Identifier final {
public:
    Identifier() = delete;

    // namespace: [a-z0-9_.-], path: [a-z0-9_.-/]; at most one ':' and neither part may be empty.
    [[nodiscard]] static bool isValid(std::string_view id);
};

} // namespace companion
