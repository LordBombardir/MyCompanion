#include "companion/component/behavior/KineticWeapon/KineticNativeUseSoundContext.h"

#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/behavior/KineticWeapon/OwnedKineticCharges.h"
#include "companion/component/types/KineticWeaponComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/sound/SoundEventIdentifier.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/UseModifiersItemComponent.h>

namespace companion {

thread_local KineticNativeUseSoundContext* KineticNativeUseSoundContext::mCurrent = nullptr;

KineticNativeUseSoundContext::KineticNativeUseSoundContext(
    Player&              player,
    ItemStackBase const& item,
    HandSlot             hand
) noexcept
: mPlayer(&player),
  mPrevious(mCurrent) {
    mCurrent = this;
    try {
        if (!isKineticWeaponRuntimeEnabled() || hand != HandSlot::Mainhand || player.mRemoved || item.isNull()
            || !item.mItem || !KineticWeaponComponent::get(item)) {
            return;
        }

        mOwner = player.getEntityContext().getWeakRef();

        auto const* modifiers = static_cast<UseModifiersItemComponent const*>(
            item.mItem->getComponent(HashedString{"minecraft:use_modifiers"})
        );
        if (!modifiers) return;

        std::optional<::SoundEventIdentifier> const& start = modifiers->mStartSound.get();
        if (start) {
            mNativeSound = &*start;
        }
    } catch (...) {
        mNativeSound = nullptr;
    }
}

KineticNativeUseSoundContext::~KineticNativeUseSoundContext() { mCurrent = mPrevious; }

bool KineticNativeUseSoundContext::suppresses(Player const& player, ::SoundEventIdentifier const& sound) noexcept {
    try {
        if (!isKineticWeaponRuntimeEnabled() || player.mRemoved) return false;
        for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
            if (scope->mPlayer != &player) continue;
            // An unrelated inner use for this player is a barrier. Comparing the
            // source object also preserves other sounds with the same event ID.
            if (scope->mNativeSound != &sound || !scope->mOwner) return false;
            auto owner = scope->mOwner->tryUnwrap();
            return owner && &*owner == &player && OwnedKineticCharges::owns(player);
        }
    } catch (...) {}
    return false;
}

} // namespace companion
