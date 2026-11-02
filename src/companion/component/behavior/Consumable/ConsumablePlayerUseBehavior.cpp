#include "companion/component/behavior/Consumable/ConsumablePlayerUseBehavior.h"

#include "companion/component/behavior/Consumable/ConsumableUseContext.h"
#include "companion/component/behavior/Consumable/ServerConsumableUseBroadcast.h"

#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

void ConsumablePlayerUseBehavior::afterStart(
    Player&            player,
    ItemStack const&   source,
    std::optional<int> customDuration
) {
    auto const& active = *player.mItemInUse->mItem;
    if (customDuration && *customDuration > 0 && !active.isNull() && active.matchesItem(source)
        && active.hasSameUserData(source)) {
        ConsumableUseContext::markUsed(player);
    }

    ServerConsumableUseBroadcast::tick(player, true);
}

void ConsumablePlayerUseBehavior::afterStop(Player& player) { ServerConsumableUseBroadcast::tick(player, true); }

} // namespace companion
