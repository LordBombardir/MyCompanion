#include "companion/component/behavior/InteractAnimation/InteractStabMotion.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace companion {

namespace {

float progress(double value, double begin, double end) {
    return static_cast<float>(std::clamp((value - begin) / (end - begin), 0.0, 1.0));
}

} // namespace

std::optional<InteractStabMotion> InteractStabMotion::sample(float time, int duration) {
    if (!std::isfinite(time) || duration <= 0) return std::nullopt;
    time = std::clamp(time, 0.0f, 1.0f);

    // Local vanilla 26.51 player.entity.json: normalized attack_time, base
    // duration in seconds. Double endpoints also cover INT32_MAX tick durations.
    double const ratio   = 20.0 / static_cast<double>(duration);
    float const  raise   = progress(time, 0.0, 0.05 * ratio);
    float const  thrust  = progress(time, 0.05 * ratio, 0.2 * ratio);
    float const  recover = progress(time, 1.0 - 0.6 * ratio, 1.0);
    float const  a       = (1.0f - std::cos(std::numbers::pi_v<float> * raise)) * 0.5f;
    float const  b       = thrust * thrust;
    float const  c       = recover <= 0.0f ? 0.0f
                         : recover >= 1.0f ? 1.0f
                         : recover < 0.5f  ? std::exp2(20.0f * recover - 10.0f) * 0.5f
                                           : (2.0f - std::exp2(-20.0f * recover + 10.0f)) * 0.5f;
    return InteractStabMotion{
        Vec3{(a - b) * 4.0f, (c - a) * 3.0f, (a - b) * 26.0f},
        (a - c) * 20.0f,
        (c - a) * 60.0f,
        (a - c) * 40.0f,
        a * 90.0f - b * 120.0f + c * 30.0f,
        (b - c) * 60.0f,
        (c - b) * 6.0f
    };
}

} // namespace companion
