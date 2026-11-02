#include "companion/component/behavior/Consumable/ConsumableRenderContext.h"

#include "companion/component/behavior/Consumable/ConsumableAnimationState.h"

#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

std::shared_mutex                     ConsumableRenderContext::mMutex;
thread_local ConsumableRenderContext* ConsumableRenderContext::mCurrent = nullptr;

ConsumableRenderContext::ConsumableRenderContext(Player* player, ItemStack const& item)
: mLock(mMutex, std::defer_lock),
  mPrevious(mCurrent) {
    // Nested rendering on this thread already holds the shared lock. shared_mutex
    // does not promise recursive acquisition, so only the outer scope takes it.
    if (!mPrevious) mLock.lock();

    try {
        if (player) {
            if (auto const state = ConsumableAnimationState::get(*player, &item)) {
                mNativeItem = item.mItem.get();
                mAnimation  = state->mAnimation;
            }
        }
    } catch (...) {
        // A presentation failure falls back to the native animation; it cannot
        // escape through the instruction adapter into an unrelated game frame.
        mNativeItem = nullptr;
        mAnimation.reset();
    }

    mCurrent = this;
}

ConsumableRenderContext::~ConsumableRenderContext() { mCurrent = mPrevious; }

unsigned ConsumableRenderContext::animation(Item const* item) noexcept {
    if (!item) return 0;
    if (mCurrent && mCurrent->mNativeItem == item && mCurrent->mAnimation) {
        return static_cast<unsigned>(*mCurrent->mAnimation);
    }

    SharedTypes::Legacy::UseAnimation const native = item->mUseAnim;
    return static_cast<unsigned>(native);
}

std::unique_lock<std::shared_mutex> ConsumableRenderContext::lockRendering() { return std::unique_lock{mMutex}; }

} // namespace companion
