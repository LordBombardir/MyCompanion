#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Consumable/ConsumablePlayerUseBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponStartContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerStartUsingComponentsHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::startUsingItem,
    void,
    ItemStack const& item,
    int              duration,
    HandSlot         hand
) {
    auto const owner = getEntityContext().getWeakRef();

    ItemStack const source(item);

    auto const native  = ConsumableBehavior::nativeDuration(item);
    auto const kinetic =
        hand == HandSlot::Mainhand ? KineticWeaponBehavior::durationOverride(item, native) : std::nullopt;
    auto const custom  = kinetic ? std::nullopt : ConsumableBehavior::durationOverride(item, native);

    if (kinetic) duration = *kinetic;
    else if (custom) duration = *custom;

    {
        KineticWeaponStartContext const context(getEntityContext(), KineticWeaponStartContext::Source::ItemInUse);
        origin(item, duration, hand);
    }

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != this || alive->mRemoved) return;

    ConsumablePlayerUseBehavior::afterStart(*this, source, custom);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerStopUsingComponentsHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::stopUsingItem,
    void
) {
    auto const owner = getEntityContext().getWeakRef();
    origin();

    auto alive = owner.tryUnwrap();
    if (alive && &*alive == this && !alive->mRemoved) {
        ConsumablePlayerUseBehavior::afterStop(*this);
    }
}

} // namespace companion
