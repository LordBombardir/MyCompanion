#include "companion/component/behavior/InteractAnimation/InteractHandMotion.h"

#include "companion/component/behavior/InteractAnimation/InteractStabMotion.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace companion {

std::optional<InteractHandMotion> InteractHandMotion::sample(InteractAnimationType type, float time, int duration) {
    if (!std::isfinite(time) || duration <= 0) return std::nullopt;

    time = std::clamp(time, 0.0f, 1.0f);
    if (type == InteractAnimationType::Stab) {
        auto const stab = InteractStabMotion::sample(time, duration);
        if (!stab) return std::nullopt;

        constexpr float kModelUnitsPerWorldUnit = 40.0f;
        return InteractHandMotion{
            Vec3{
                 stab->mFirstPersonOffset.x / kModelUnitsPerWorldUnit,
                 stab->mFirstPersonOffset.y / kModelUnitsPerWorldUnit,
                 stab->mFirstPersonOffset.z / kModelUnitsPerWorldUnit
            },
            Vec3{0.0f,                                                 stab->mFirstPersonYaw, stab->mFirstPersonRoll}
        };
    }

    if (type != InteractAnimationType::Whack) return std::nullopt;

    // Generic first-person branch, client 26.51.1: base yaw +45 degrees,
    // then Y(-20*sin(t*t*pi)), Z(-20*sin(sqrt(t)*pi)), X(-80*sin(sqrt(t)*pi)).
    // Conjugating by the grip yaw isolates motion from the native resting grip.
    float const rootWave    = std::sin(std::sqrt(time) * std::numbers::pi_v<float>);
    float const squaredWave = std::sin(time * time * std::numbers::pi_v<float>);

    return InteractHandMotion{
        Vec3{0.0f,              0.0f,                 0.0f             },
        Vec3{-80.0f * rootWave, -20.0f * squaredWave, -20.0f * rootWave},
        45.0f
    };
}

} // namespace companion
