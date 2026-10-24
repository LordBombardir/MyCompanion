#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsOnCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isOnCooldown,
    bool,
    Player&                       player,
    SharedTypes::ItemCooldownType type
) {
    if (UseCooldownBehavior(*this).isBlocked(player)) {
        return true;
    }

    return origin(player, type);
}

} // namespace companion
