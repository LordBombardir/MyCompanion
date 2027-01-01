#include "companion/component/behavior/Dye/SignDyeContext.h"

#include "companion/component/behavior/Dye/DyeRuntime.h"
#include "companion/component/types/DyeComponent.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

thread_local SignDyeContext const* SignDyeContext::mCurrent = nullptr;

SignDyeContext::SignDyeContext(ItemStackBase const& stack) : mPrevious(mCurrent) {
    if (!stack.isNull() && stack.mItem) {
        mItem  = stack.mItem.get();
        mColor = DyeComponent::get(stack);
    }

    // Ordinary, malformed and empty nested stacks also establish a barrier.
    mCurrent = this;
}

SignDyeContext::~SignDyeContext() { mCurrent = mPrevious; }

std::optional<ItemColor> SignDyeContext::color(Item const* item) {
    if (!isDyeRuntimeEnabled() || !item || !mCurrent || mCurrent->mItem != item) {
        return std::nullopt;
    }

    return mCurrent->mColor;
}

} // namespace companion
