#include "companion/component/behavior/KineticWeapon/KineticUseMotion.h"

#include "companion/component/structs/KineticWeapon.h"

#include <ll/api/memory/Signature.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace companion {

namespace {

using Ease = float (*)(float, float, float);

struct NativeEasing {
    Ease mInOutElastic;
    Ease mOutCirc;
    Ease mInCirc;
    Ease mInOutBack;
};

NativeEasing const& nativeEasing() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for these mce::Math easing functions used by the native spear animation.
    static NativeEasing const easing{
        reinterpret_cast<Ease>(
            "56 48 83 EC 40 0F 29 7C 24 30 0F 29 74 24 20 0F 57 DB 0F 2E D3 75 ?? 0F 8B ?? ?? ?? ??"_sig.resolve()
        ),
        reinterpret_cast<Ease>(
            "48 83 EC 48 0F 29 7C 24 30 0F 29 74 24 20 0F 28 F1 F3 0F 58 15 ?? ?? ?? ?? F3 0F 5C F0"_sig.resolve()
        ),
        reinterpret_cast<Ease>(
            "48 83 EC 48 0F 29 7C 24 30 0F 29 74 24 20 0F 28 F1 F3 0F 5C F0 F3 0F 59 D2 F3 0F 10 0D ?? ?? ?? ??"_sig
                .resolve()
        ),
        reinterpret_cast<Ease>(
            "F3 0F 5C C8 F3 0F 58 D2 F3 0F 10 1D ?? ?? ?? ?? 0F 2E DA 76 ?? F3 0F 59 0D ?? ?? ?? ??"_sig.resolve()
        ),
    };
    return easing;
}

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
    auto const& easing = nativeEasing();
    if (!easing.mInOutElastic || !easing.mOutCirc || !easing.mInCirc || !easing.mInOutBack) return std::nullopt;

    ticks = std::max(0.0, ticks);

    // Local vanilla 26.51 player.entity.json. Keep native easing and the
    // distinct dismount/knockback/damage windows; absent effects never expire.
    float const raise  = progress(ticks, 0.0, config.mDelayTicks);
    float const start  = progress(raise, 0.0, 0.5);
    float const middle = progress(raise, 0.5, 0.8);
    float const end    = progress(raise, 0.8, 1.0);
    float const sway   = expiration(ticks, config.mDelayTicks, config.mDismountConditions, 20);
    float const lower =
        easing.mInOutElastic(0.0f, 1.0f, expiration(ticks - 20.0, config.mDelayTicks, config.mKnockbackConditions, 40));
    float const retract   = expiration(ticks, config.mDelayTicks, config.mDamageConditions, 5);
    float const intensity = easing.mOutCirc(0.0f, 2.0f, sway) + easing.mInCirc(0.0f, -2.0f, retract);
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
        easing.mInOutBack(0.0f, -60.0f, raise) - lower * 25.0f + retract * 85.0f + fast * 0.5f,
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
