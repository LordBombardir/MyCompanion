#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"
#include "companion/component/behavior/Consumable/ServerConsumableUseBroadcast.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/player/Player.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerTickComponentsHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$normalTick,
    void
) {
    auto const owner = getEntityContext().getWeakRef();
    origin();

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != this || alive->mRemoved) return;

    ConsumablePresentationBehavior::tick(static_cast<Player&>(*alive));

    alive = owner.tryUnwrap();
    if (!alive || &*alive != this || alive->mRemoved) return;

    ServerConsumableUseBroadcast::tick(static_cast<Player&>(*alive));

    alive = owner.tryUnwrap();
    if (!alive || &*alive != this || alive->mRemoved) return;

    LodestoneTrackerBehavior::tick(static_cast<Player&>(*alive));
}

} // namespace companion
