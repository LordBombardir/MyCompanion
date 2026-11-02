#include "companion/component/behavior/Consumable/ConsumableUseState.h"

#include <algorithm>
#include <cmath>

namespace companion {

bool ConsumableUseState::isAnimation(unsigned animation) noexcept {
    using Animation = SharedTypes::Legacy::UseAnimation;
    // Validate before converting a wide wire value to the SDK's byte enum.
    switch (animation) {
    case static_cast<unsigned>(Animation::None):
    case static_cast<unsigned>(Animation::Eat):
    case static_cast<unsigned>(Animation::Drink):
    case static_cast<unsigned>(Animation::Block):
    case static_cast<unsigned>(Animation::Bow):
    case static_cast<unsigned>(Animation::Spear):
    case static_cast<unsigned>(Animation::Crossbow):
    case static_cast<unsigned>(Animation::Spyglass):
    case static_cast<unsigned>(Animation::GoatHorn):
    case static_cast<unsigned>(Animation::Brush):
        return true;
    default:
        return false;
    }
}

bool ConsumableUseState::isValid() const noexcept {
    return isAnimation(static_cast<unsigned>(mAnimation)) && mDuration > 0 && mRemaining > 0 && mRemaining <= mDuration;
}

std::optional<ConsumableUseState> ConsumableUseState::advanced(std::uint64_t ticks) const noexcept {
    if (!isValid() || ticks >= static_cast<std::uint64_t>(mRemaining)) return std::nullopt;
    auto result = *this;

    result.mRemaining -= static_cast<int>(ticks);
    return result;
}

float ConsumableUseState::startupProgress() const {
    using Animation = SharedTypes::Legacy::UseAnimation;
    if ((mAnimation != Animation::Eat && mAnimation != Animation::Drink) || !isValid()) return 0.0f;

    // Keep the native eight-tick raise independent of custom duration. Native
    // maxDuration - 24 would divide by zero at exactly 24 ticks.
    return std::clamp(
        static_cast<float>(mDuration - mRemaining) / static_cast<float>(std::min(8, mDuration)),
        0.0f,
        1.0f
    );
}

float ConsumableUseState::intervalProgress() const {
    using Animation = SharedTypes::Legacy::UseAnimation;
    if ((mAnimation != Animation::Eat && mAnimation != Animation::Drink) || !isValid()) return 0.0f;

    int const chewing = mDuration - mRemaining - std::min(8, mDuration);
    return chewing > 0 ? static_cast<float>(chewing % 4) * 0.25f : 0.0f;
}

float ConsumableUseState::normalizedProgress() const {
    if (!isValid()) return 0.0f;
    // Player pre_animation divides main_hand_item_use_duration (remaining ticks)
    // by main_hand_item_max_duration. Crossbow bones use 1 - this value.
    if (mRemaining == mDuration) return 1.0f;
    // Large int32 timers must still leave the initial controller gate after the
    // first tick, even when float division would round the fraction back to 1.
    return std::min(static_cast<float>(mRemaining) / static_cast<float>(mDuration), std::nextafter(1.0f, 0.0f));
}

float ConsumableUseState::chargeProgress() const {
    if (mAnimation != SharedTypes::Legacy::UseAnimation::Spear || !isValid()) return 0.0f;
    // LegacyMolangVariableUpdate uses a ten-tick charge for the spear pose,
    // independently of the item's maximum use duration.
    return std::min(1.0f, static_cast<float>(mDuration - mRemaining) / 10.0f);
}

} // namespace companion
