#include "companion/component/behavior/KineticWeapon/KineticSoundAttempt.h"

#include "companion/component/behavior/KineticWeapon/KineticSoundBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"

#include <mc/world/actor/Actor.h>

namespace companion {

KineticSoundAttempt::KineticSoundAttempt(Actor& owner, std::optional<SoundEvent> const& sound) noexcept {
    try {
        if (!sound || sound->empty() || owner.isClientSide() || owner.mRemoved) return;

        mOwner     = owner.getEntityContext().getWeakRef();
        mLevel     = &owner.getLevel();
        mDimension = owner.getDimensionId();
        mPosition  = owner.getPosition();
        mSound     = sound;
        mActor     = &owner;
    } catch (...) {
        mActor = nullptr;
    }
}

void KineticSoundAttempt::finish() noexcept {
    if (mFinished) return;
    mFinished = true;

    try {
        if (!mActor || !mOwner || !mSound || !isKineticWeaponRuntimeEnabled()) return;

        auto owner = mOwner->tryUnwrap();
        if (!owner || &*owner != mActor || owner->mRemoved || owner->isClientSide() || &owner->getLevel() != mLevel
            || owner->getDimensionId() != *mDimension) {
            return;
        }

        KineticSoundBehavior::play(*mActor, *mSound, mPosition);
    } catch (...) {}
}

} // namespace companion
