#include "companion/component/behavior/Consumable/ConsumableUseState.h"

#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/types/ConsumableComponent.h"

#include <mc/entity/components/ItemInUseComponent.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

std::optional<ConsumableUseState> ConsumableUseState::capture(Player const& player, ItemStackBase const* rendered) {
    if (!player.isAlive()) return std::nullopt;

    auto const& active = *player.mItemInUse->mItem;
    auto const& held   = player.getCarriedItem();
    if (active.isNull() || held.isNull() || !active.matchesItem(held) || !active.hasSameUserData(held)) {
        return std::nullopt;
    }

    if (rendered && (rendered->isNull() || !active.matchesItem(*rendered) || !active.hasSameUserData(*rendered))) {
        return std::nullopt;
    }

    auto const timer = player.getEntityContext().tryGetComponent<ItemInUseComponent>();
    if (!timer || timer->mItem->get() != active.mItem.get() || timer->mDuration <= 0) {
        return std::nullopt;
    }

    auto const config = ConsumableComponent::get(active);
    if (!config || !ConsumableBehavior::durationOverride(active, ConsumableBehavior::nativeDuration(active))) {
        return std::nullopt;
    }

    ConsumableUseState const state{config->nativeAnimation(), config->durationTicks(), timer->mDuration};
    return state.isValid() ? std::optional{state} : std::nullopt;
}

} // namespace companion
