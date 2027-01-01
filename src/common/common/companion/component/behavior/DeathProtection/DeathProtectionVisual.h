#pragma once

#include <bit>
#include <cstdint>

namespace companion {

// TalismanActivate normally carries zero. A custom protector supplies the
// consumed item's vanilla id/aux so its last unit can still be shown on screen.
struct DeathProtectionVisual {
    std::int16_t  mItemId;
    std::uint16_t mAux;

    [[nodiscard]] int encode() const {
        auto const bits =
            static_cast<std::uint32_t>(static_cast<std::uint16_t>(mItemId)) | (static_cast<std::uint32_t>(mAux) << 16);
        return std::bit_cast<std::int32_t>(bits);
    }

    [[nodiscard]] static DeathProtectionVisual decode(int value) {
        auto const bits = std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(value));
        return {std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(bits)), static_cast<std::uint16_t>(bits >> 16)};
    }
};

} // namespace companion
