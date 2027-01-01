#pragma once

#include <mc/deps/core/math/Vec3.h>

#include <optional>

namespace companion {

struct InteractStabMotion {
    Vec3  mFirstPersonOffset;
    float mFirstPersonYaw;
    float mFirstPersonRoll;
    float mFirstPersonAttachableRoll;
    float mThirdPersonArmPitch;
    float mThirdPersonItemPitch;
    float mThirdPersonAttachableZ;

    // Offset uses vanilla's model units (40 per world unit); rotations use degrees.
    [[nodiscard]] static std::optional<InteractStabMotion> sample(float time, int duration);
};

} // namespace companion
