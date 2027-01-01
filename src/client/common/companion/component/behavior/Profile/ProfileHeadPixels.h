#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace companion {

enum class ProfileHeadLayer {
    Base,
    Outer,
};

struct ProfileHeadPixels {
    uint32_t             mSize;
    std::vector<uint8_t> mRgba;
};

// Reuses the native head cube for two concentric layers. The outer UV island
// (32..64, 0..16 in a 64px skin) is mapped to the base cube's UV island.
std::optional<ProfileHeadPixels>
makeProfileHeadPixels(uint32_t width, uint32_t height, std::span<uint8_t const> rgba, ProfileHeadLayer layer);

} // namespace companion
