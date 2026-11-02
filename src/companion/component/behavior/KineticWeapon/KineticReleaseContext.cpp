#include "companion/component/behavior/KineticWeapon/KineticReleaseContext.h"

#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/behavior/KineticWeapon/OwnedKineticCharges.h"
#include "companion/component/types/KineticWeaponComponent.h"

#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

KineticReleaseContext::KineticReleaseContext(Player& player) noexcept {
    try {
        if (!isKineticWeaponRuntimeEnabled() || player.mRemoved || !OwnedKineticCharges::owns(player)
            || !player.getStatusFlag(ActorFlags::Usingitem))
            return;

        auto const& active = *player.mItemInUse->mItem;
        if (active.isNull() || !KineticWeaponComponent::get(active)) return;

        auto owner = player.getEntityContext().getWeakRef();
        mCooldown.emplace(active, player);

        if (!mCooldown->getCooldown().hasCooldown()) {
            mCooldown.reset();
            return;
        }

        mOwner  = std::move(owner);
        mPlayer = &player;
    } catch (...) {
        mCooldown.reset();
    }
}

void KineticReleaseContext::finish() noexcept {
    if (mFinished) return;
    mFinished = true;

    try {
        if (!mPlayer || !mOwner || !mCooldown || !isKineticWeaponRuntimeEnabled()) return;
        auto owner = mOwner->tryUnwrap();

        if (!owner || &*owner != mPlayer || owner->mRemoved || !owner->isPlayer()) return;
        // A canceled release keeps the active use. A native cooldown written
        // during origin already claimed this same snapshot and is not repeated.
        if (!mPlayer->mItemInUse->mItem->isNull() || mPlayer->getStatusFlag(ActorFlags::Usingitem)) return;
        if (mCooldown->claimStart()) mCooldown->getCooldown().start(*mPlayer);
    } catch (...) {}
}

} // namespace companion
