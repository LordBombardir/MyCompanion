#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ItemUseMethod.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseStartCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::startCooldown,
    void,
    Player&                       player,
    SharedTypes::ItemCooldownType type
) {
    UseCooldownBehavior(*this).start(player);

    origin(player, type);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemUseTimeDepletedHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$useTimeDepleted,
    ItemUseMethod,
    ItemStack& inoutInstance,
    Level*     level,
    Player*    player
) {
    auto const result = origin(inoutInstance, level, player);

    if (player) {
        UseCooldownBehavior(inoutInstance).start(*player);
    }

    return result;
}

} // namespace companion
