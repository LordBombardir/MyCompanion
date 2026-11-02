#pragma once

#include <string_view>

namespace companion {

class Base64Utils final {
public:
    // Validate a non-empty standard Base64 payload before LL's decoder reads
    // four characters at a time. Transport-specific size limits stay at callers.
    [[nodiscard]] static constexpr bool isValid(std::string_view value) {
        if (value.empty() || value.size() % 4 != 0) return false;

        bool padding = false;

        unsigned paddingCount = 0;
        for (unsigned char c : value) {
            if (c == '=') {
                padding = true;
                if (++paddingCount > 2) return false;
            } else if (
                padding
                || !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/')
            ) {
                return false;
            }
        }

        return true;
    }
};

} // namespace companion
