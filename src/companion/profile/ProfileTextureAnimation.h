#pragma once

#include <mc/deps/nbt/CompoundTag.h>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace companion {

struct ProfileImage;

enum class ProfileAnimationExpression : uint8_t { Linear, Blinking };

struct ProfileTextureAnimation {
    static constexpr size_t   kMaxBytes  = 4 * 1024 * 1024;
    static constexpr uint32_t kMaxFrames = 256;

    uint32_t                   mWidth      = 0;
    uint32_t                   mHeight     = 0;
    uint32_t                   mFrames     = 0;
    uint32_t                   mAtlasX     = 0;
    uint32_t                   mAtlasY     = 0;
    ProfileAnimationExpression mExpression = ProfileAnimationExpression::Linear;
    std::vector<uint8_t>       mRgba;

    bool operator==(ProfileTextureAnimation const&) const = default;

    bool        isValid(ProfileImage const& atlas) const;
    bool        applyFrame(ProfileImage& atlas, uint32_t frame) const;
    CompoundTag toNbt() const;

    static void writeAll(CompoundTag& tag, std::span<ProfileTextureAnimation const> animations);
    static std::optional<std::vector<ProfileTextureAnimation>>
    readAll(CompoundTag const& tag, ProfileImage const& atlas);
};

} // namespace companion
