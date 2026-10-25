#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/gamemode/GameMode.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemUsedOnEventContext.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    GameModeUseItemCooldownHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::$useItem,
    bool,
    ItemStack& item,
    HandSlot   handSlot
) {
    UseCooldownContext const context(item, mPlayer);

    auto const& cooldown = context.getCooldown();
    if (cooldown.isBlocked(mPlayer)) return false;

    bool const result = origin(item, handSlot);

    // Only changed stacks confirm immediate use. Eating/drinking starts its timer
    // at the completion notification, after the animation finishes.
    if (result && mPlayer.mItemInUse->mItem->isNull()) cooldown.start(mPlayer);
    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackUseOnCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStack,
    &ItemStack::useOn,
    InteractionResult,
    Actor&                 actor,
    BlockPos const&        position,
    uchar                  face,
    HandSlot               handSlot,
    Vec3 const&            hit,
    ItemUsedOnEventContext eventContext
) {
    // Block interaction (opening containers, pressing buttons) happens before
    // this item-use boundary and must remain available during item cooldown.
    if (!actor.isPlayer()) {
        return origin(actor, position, face, handSlot, hit, eventContext);
    }

    auto& player = static_cast<Player&>(actor);

    UseCooldownContext const context(*this, player);

    auto const& cooldown = context.getCooldown();
    if (cooldown.isBlocked(player)) return {};

    auto const result = origin(actor, position, face, handSlot, hit, eventContext);
    if (result.mSuccess) cooldown.start(player);

    return result;
}

} // namespace companion
