#include "companion/component/behavior/KineticWeapon/KineticUseMotion.h"

#include "companion/component/structs/KineticWeapon.h"

#include <mc/deps/core/math/Math.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace companion {

namespace {

float progress(double value, double begin, double end) {
    if (begin == end) return value >= end ? 1.0f : 0.0f;
    return static_cast<float>(std::clamp((value - begin) / (end - begin), 0.0, 1.0));
}

float expiration(double ticks, int delay, std::optional<KineticWeapon::Condition> const& condition, int window) {
    if (!condition) return 0.0f;

    double const end = static_cast<double>(delay) + condition->mMaxDurationTicks;
    return progress(ticks, end - window, end);
}

} // namespace

std::optional<KineticUseMotion> KineticUseMotion::sample(KineticWeapon const& config, double ticks) {
    if (!std::isfinite(ticks) || !std::isfinite(config.mForwardMovement)) return std::nullopt;

    ticks = std::max(0.0, ticks);

    // Local vanilla 26.51 player.entity.json. Keep native easing and the
    // distinct dismount/knockback/damage windows; absent effects never expire.
    float const raise  = progress(ticks, 0.0, config.mDelayTicks);
    float const start  = progress(raise, 0.0, 0.5);
    float const middle = progress(raise, 0.5, 0.8);
    float const end    = progress(raise, 0.8, 1.0);
    float const sway   = expiration(ticks, config.mDelayTicks, config.mDismountConditions, 20);
    float const lower  = mce::Math::easeInOutElastic(
        0.0f,
        1.0f,
        expiration(ticks - 20.0, config.mDelayTicks, config.mKnockbackConditions, 40)
    );
    float const retract   = expiration(ticks, config.mDelayTicks, config.mDamageConditions, 5);
    float const intensity = mce::Math::easeOutCirc(0.0f, 2.0f, sway) + mce::Math::easeInCirc(0.0f, -2.0f, retract);
    // Molang sin takes degrees. Reduce the time before multiplication so very
    // long sessions retain finite, bounded oscillation inputs.
    double const     angle                   = std::fmod(ticks, 360.0) * std::numbers::pi / 180.0;
    float const      slow                    = static_cast<float>(std::sin(angle * 19.0)) * intensity;
    float const      fast                    = static_cast<float>(std::sin(angle * 30.0)) * intensity;
    constexpr double kModelUnitsPerWorldUnit = 40.0;
    double const     forward =
        static_cast<double>(config.mForwardMovement) * raise * (1.0 - retract) * kModelUnitsPerWorldUnit;
    double const z = (start * 0.05 - end * 0.05 + slow * 0.005) * kModelUnitsPerWorldUnit - forward;
    if (std::abs(z) > std::numeric_limits<float>::max()) {
        return std::nullopt;
    }

    return KineticUseMotion{
        Vec3{
             (start * 0.05f - end * 0.05f + slow * 0.005f) * 40.0f,
             (-start * 0.075f + middle * 0.075f + fast * 0.01f) * 40.0f,
             static_cast<float>(z)
        },
        raise * 20.0f + lower * 20.0f + slow * 0.5f - retract * 40.0f,
        mce::Math::easeInOutBack(0.0f, -60.0f, raise) - lower * 25.0f + retract * 85.0f + fast * 0.5f,
        progress(raise, 0.5, 0.55) * -50.0f + sway * 90.0f - retract * 40.0f,
        Vec3{
             -start * 40.0f + middle * 30.0f - end * 20.0f + lower * 20.0f + retract * 10.0f + slow * 0.6f,
             fast,                                                       slow * 0.5f
        },
        raise * 60.0f - retract * 60.0f,
        raise * 90.0f - sway * 90.0f,
        static_cast<float>(forward / kModelUnitsPerWorldUnit)
    };
}

} // namespace companion
