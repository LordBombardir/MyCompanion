#include "companion/component/behavior/Profile/ProfileHeadPixels.h"

namespace companion {

std::optional<ProfileHeadPixels>
makeProfileHeadPixels(uint32_t width, uint32_t height, std::span<uint8_t const> rgba, ProfileHeadLayer layer) {
    if (width < 64 || width > 1024 || width % 64 != 0 || height < width / 4 || height > 1024
        || rgba.size() != static_cast<size_t>(width) * height * 4) {
        return std::nullopt;
    }

    ProfileHeadPixels result{width, std::vector<uint8_t>(static_cast<size_t>(width) * width * 4)};
    uint32_t const    offset = layer == ProfileHeadLayer::Outer ? width / 2 : 0;

    bool visible = false;

    for (uint32_t y = 0; y < width / 4; ++y) {
        for (uint32_t x = 0; x < width / 2; ++x) {
            auto const source = (static_cast<size_t>(y) * width + x + offset) * 4;
            auto const target = (static_cast<size_t>(y) * width + x) * 4;

            result.mRgba[target]     = rgba[source];
            result.mRgba[target + 1] = rgba[source + 1];
            result.mRgba[target + 2] = rgba[source + 2];
            result.mRgba[target + 3] = layer == ProfileHeadLayer::Base ? 255 : rgba[source + 3];

            visible = visible || result.mRgba[target + 3] != 0;
        }
    }

    return visible ? std::optional(std::move(result)) : std::nullopt;
}

} // namespace companion
