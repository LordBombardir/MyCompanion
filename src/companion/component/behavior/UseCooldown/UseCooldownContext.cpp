#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"
#include "companion/component/behavior/UseCooldown/CooldownCategory.h"

#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {
namespace {
thread_local UseCooldownContext* sContext = nullptr;
}

UseCooldownContext::UseCooldownContext(ItemStackBase const& stack, Player& player)
: mPrevious(sContext),
  mItem(stack.mItem.get()),
  mPlayer(&player),
  mCooldown(stack),
  mNativeCategory(
      mItem ? HashedString(qualifyCooldownCategory(mItem->getCooldownCategory().getString())) : HashedString()
  ) {
    // Even an item without a component masks an outer context for the same Item singleton.
    sContext = this;
}

UseCooldownContext::~UseCooldownContext() { sContext = mPrevious; }

UseCooldownContext* UseCooldownContext::find(Item const* item, Player const* player) {
    if (!sContext || !sContext->mCooldown.hasCooldown()) return nullptr;
    if (item && sContext->mItem != item) return nullptr;
    if (player && sContext->mPlayer != player) return nullptr;
    return sContext;
}

UseCooldownBehavior const& UseCooldownContext::getCooldown() const { return mCooldown; }

bool UseCooldownContext::matchesCategory(HashedString const& category) const {
    auto const qualified = qualifyCooldownCategory(category.getString());
    return qualified == mCooldown.getCategory().getString()
        || (!mNativeCategory.getString().empty() && qualified == mNativeCategory.getString());
}

bool UseCooldownContext::claimStart() {
    if (mStarted) {
        return false;
    }

    mStarted = true;
    return true;
}

} // namespace companion
