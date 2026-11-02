#include "companion/component/behavior/KineticWeapon/KineticContactContext.h"

#include "companion/component/behavior/KineticWeapon/KineticSoundBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"

#include <mc/world/actor/Actor.h>

namespace companion {

thread_local KineticContactContext* KineticContactContext::mCurrent = nullptr;

KineticContactContext::KineticContactContext(Actor* owner, DealKineticDamageComponent const& component) noexcept
: mActor(owner),
  mComponent(&component),
  mPrevious(mCurrent) {
    mCurrent = this;
    try {
        if (!owner || !isKineticWeaponRuntimeEnabled() || owner->mRemoved || owner->isClientSide()) return;

        mOwner     = owner->getEntityContext().getWeakRef();
        mLevel     = &owner->getLevel();
        mDimension = owner->getDimensionId();
        mSound     = KineticSoundBehavior::hitSound(*owner);
    } catch (...) {
        mSound.reset();
    }
}

KineticContactContext::~KineticContactContext() { mCurrent = mPrevious; }

std::optional<SoundEvent>
KineticContactContext::hitSound(Actor& owner, DealKineticDamageComponent const& component) noexcept {
    try {
        for (auto* context = mCurrent; context; context = context->mPrevious) {
            if (context->mComponent != &component) continue;
            // The first matching component is a barrier even for a missing sound,
            // failed capture or changed owner. Never inherit an older snapshot.
            if (context->mActor != &owner || !context->mOwner || !context->mDimension) return std::nullopt;

            auto live = context->mOwner->tryUnwrap();
            if (!live || &*live != &owner || live->mRemoved || live->isClientSide()
                || &live->getLevel() != context->mLevel || live->getDimensionId() != *context->mDimension) {
                return std::nullopt;
            }

            return context->mSound;
        }
        return KineticSoundBehavior::hitSound(owner);
    } catch (...) {
        return std::nullopt;
    }
}

} // namespace companion
