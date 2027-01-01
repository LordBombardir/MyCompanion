#pragma once

#include "companion/component/behavior/Consumable/ConsumableUseState.h"

class ItemStack;
class Player;

namespace companion {

struct ConsumableAnimationState final : ConsumableUseState {
    ConsumableAnimationState(SharedTypes::Legacy::UseAnimation animation, int duration, int remaining)
    : ConsumableUseState{animation, duration, remaining} {}
    [[nodiscard]] static std::optional<ConsumableAnimationState>
    get(Player const& player, ItemStack const* rendered = nullptr);
};

} // namespace companion
