#pragma once

#include "companion/profile/CachedPlayerProfile.h"

#include <optional>
#include <span>
#include <string>

namespace companion {

struct ProfileHeadLayerData {
    std::string                            mGeometry;
    ProfileImage                           mImage;
    uint32_t                               mTextureHeight = 0;
    std::optional<ProfileTextureAnimation> mAnimation;
};

struct ProfileHeadAppearance {
    ProfileImage                         mImage;
    std::string                          mGeometry;
    std::vector<ProfileTextureAnimation> mAnimations;

    // Combine server-supplied Persona layers into one head and atlas. Animation
    // strips retain all frames and target their layer's rectangle in that atlas.
    static std::optional<ProfileHeadAppearance> assemble(std::span<ProfileHeadLayerData const> layers);
};

} // namespace companion
