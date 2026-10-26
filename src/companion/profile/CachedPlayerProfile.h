#pragma once

#include "companion/profile/ProfileTextureAnimation.h"

#include <cstdint>

#include <mc/deps/nbt/CompoundTag.h>

#include <optional>
#include <string>
#include <vector>

namespace companion {

struct ProfileImage {
    uint32_t             mWidth  = 0;
    uint32_t             mHeight = 0;
    std::vector<uint8_t> mRgba;

    bool operator==(ProfileImage const&) const = default;

    bool isValid() const;

    CompoundTag toNbt() const;

    static std::optional<ProfileImage> fromNbt(CompoundTag const& tag);
};

struct CachedPlayerProfile {
    std::string                          mId;
    std::string                          mName;
    std::string                          mModel = "slim";
    std::string                          mGeometry;
    ProfileImage                         mSkin;
    ProfileImage                         mCape;
    std::vector<ProfileTextureAnimation> mAnimations;
    std::vector<std::string>             mSkinAliases;
    std::vector<std::string>             mCapeAliases;

    CompoundTag toNbt() const;

    static std::optional<CachedPlayerProfile> fromNbt(CompoundTag const& tag);
};

} // namespace companion
