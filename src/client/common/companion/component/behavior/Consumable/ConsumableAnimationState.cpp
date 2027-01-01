#include "companion/component/behavior/Consumable/ConsumableAnimationState.h"
#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"

#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

std::optional<ConsumableAnimationState> ConsumableAnimationState::get(Player const& player, ItemStack const* rendered) {
    auto const state = player.isClientSide() && !player.isLocalPlayer()
                         ? ClientConsumableUseSession::getInstance().state(player, rendered)
                         : ConsumableUseState::capture(player, rendered);
    if (!state) return std::nullopt;

    return ConsumableAnimationState{state->mAnimation, state->mDuration, state->mRemaining};
}

} // namespace companion
