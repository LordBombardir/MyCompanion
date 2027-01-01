#pragma once

#include "companion/component/structs/InteractAnimation.h"

#include <mc/deps/core/math/Vec3.h>

#include <optional>

namespace companion {

struct InteractHandMotion {
    Vec3  mOffset;
    Vec3  mRotation;
    float mGripYaw = 0.0f;

    // Offset uses world units; Euler components and the grip basis use degrees.
    [[nodiscard]] static std::optional<InteractHandMotion> sample(InteractAnimationType type, float time, int duration);
};

} // namespace companion
