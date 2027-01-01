#include "companion/component/behavior/ItemModel/ItemModelDroppedContext.h"

namespace companion {

std::shared_mutex                     ItemModelDroppedContext::mMutex;
thread_local ItemModelDroppedContext* ItemModelDroppedContext::mCurrent = nullptr;

ItemModelDroppedContext::ItemModelDroppedContext(ItemStack const& item)
: mLock(mMutex, std::defer_lock),
  mOriginal(item),
  mProjection(item),
  mPrevious(mCurrent) {
    // Nested native item-group rendering already holds this thread's lock.
    if (!mPrevious) mLock.lock();
    mCurrent = this;
}

ItemModelDroppedContext::~ItemModelDroppedContext() { mCurrent = mPrevious; }

ItemStack const& ItemModelDroppedContext::stack() const { return mProjection.stack(mOriginal); }

ItemStack const* ItemModelDroppedContext::select(ItemStack const* original) noexcept {
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (&scope->mOriginal == original) return &scope->stack();
    }

    return original;
}

std::unique_lock<std::shared_mutex> ItemModelDroppedContext::lockRendering() { return std::unique_lock{mMutex}; }

} // namespace companion
