#pragma once

#include <mc/deps/core/math/Vec3.h>

#include <optional>

namespace companion {

struct KineticWeapon;

// Inputs consumed by Bedrock's melee_spear_use animations, in model units.
struct KineticUseMotion {
    Vec3  mFirstPersonOffset;
    float mFirstPersonYaw;
    float mFirstPersonRoll;
    float mFirstPersonAttachableRoll;
    Vec3  mThirdPersonArmRotation;
    float mThirdPersonItemPitch;
    float mThirdPersonAttachableRoll;
    float mForwardOffset;

    [[nodiscard]] static std::optional<KineticUseMotion> sample(KineticWeapon const& config, double ticks);
};

} // namespace companion
