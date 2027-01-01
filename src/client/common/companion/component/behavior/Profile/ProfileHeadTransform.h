#pragma once

#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include <mc/deps/core/math/Vec3.h>

namespace companion {

struct ProfileHeadTransform {
    Vec3  mPosition;
    int   mFace;
    float mRotation;
    float mScale;

    static ProfileHeadTransform get(ProfileRenderSpace space, Vec3 const& position, int face, float rotation);
};

} // namespace companion
