#include "companion/component/util/ColorUtils.h"

#include "companion/component/util/NbtUtils.h"

#include <bit>
#include <cmath>
#include <limits>

namespace companion::color {

ll::Expected<std::uint32_t> normalizeRgb(CompoundTagVariant const& value) {
    if (auto number = nbt::asInteger(value); number && !value.is_array()) {
        if (*number < std::numeric_limits<std::int32_t>::min() || *number > std::numeric_limits<std::uint32_t>::max()) {
            return ll::makeStringError("color: expected a packed 32-bit RGB/ARGB value");
        }

        return static_cast<std::uint32_t>(*number) & 0xFFFFFFu;
    }

    if (!value.is_array() || value.get<ListTag>().size() != 3) {
        return ll::makeStringError("color: expected a packed integer or three RGB fractions");
    }

    std::uint32_t rgb = 0;
    for (auto const& channel : value.get<ListTag>()) {
        auto number = nbt::asNumber(channel);
        if (!number || !std::isfinite(*number) || *number < 0 || *number > 1) {
            return ll::makeStringError("color: RGB fractions must be finite numbers in [0, 1]");
        }

        rgb = (rgb << 8) | static_cast<std::uint32_t>(*number * 255.0);
    }

    return rgb;
}

std::int32_t opaqueArgb(std::uint32_t rgb) { return std::bit_cast<std::int32_t>(0xFF000000u | (rgb & 0xFFFFFFu)); }

} // namespace companion::color
