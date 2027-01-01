#include "companion/component/behavior/Instrument/InstrumentUseContext.h"

#include "companion/component/behavior/Instrument/InstrumentSoundBehavior.h"

#include <mc/world/actor/player/Player.h>

namespace companion {

thread_local InstrumentUseContext* InstrumentUseContext::mCurrent = nullptr;

InstrumentUseContext::InstrumentUseContext(Player& player, ItemStack const& source)
: mPlayer(player),
  mOwnerRef(player.getEntityContext().getWeakRef()),
  mSource(source),
  mConfig(InstrumentComponent::get(source)),
  mPrevious(mCurrent) {
    mCurrent = this;
}

InstrumentUseContext::~InstrumentUseContext() { mCurrent = mPrevious; }

bool InstrumentUseContext::isAlive() const {
    auto const owner = mOwnerRef.tryUnwrap();
    return owner && &*owner == &mPlayer && !owner->mRemoved && owner->isAlive();
}

bool InstrumentUseContext::matches(ItemStackBase const& stack) const {
    return !stack.isNull() && mSource.mItem.get() == stack.mItem.get() && mSource.matchesItem(stack)
        && mSource.hasSameUserData(stack);
}

std::optional<int> InstrumentUseContext::durationOverride(ItemStack const& stack) {
    auto const* context = mCurrent;
    if (!context || !context->mConfig || !context->isAlive() || !context->matches(stack)) return std::nullopt;

    return context->mConfig->durationTicks();
}

bool InstrumentUseContext::replaceSound(
    Actor&                               actor,
    SharedTypes::Legacy::LevelSoundEvent event,
    Vec3 const&                          position
) {
    auto* context = mCurrent;

    using Event = SharedTypes::Legacy::LevelSoundEvent;
    if (!context || !context->mConfig || &actor != &context->mPlayer || !context->isAlive() || event < Event::GoatCall0
        || event > Event::GoatCall7 || !context->matches(*context->mPlayer.mItemInUse->mItem)) {
        return false;
    }

    if (context->mPlayed) return true;
    context->mPlayed = true;

    try {
        InstrumentSoundBehavior::play(context->mPlayer, *context->mConfig, position);
    } catch (...) {
        // A presentation failure must not interrupt the horn's native use/cooldown.
    }

    return true;
}

} // namespace companion
