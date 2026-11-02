#include "companion/component/behavior/Enchantable/EnchantableContext.h"

#include "companion/component/behavior/Enchantable/EnchantableRuntime.h"
#include "companion/component/types/EnchantableComponent.h"

#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

thread_local EnchantableContext const* EnchantableContext::mCurrent = nullptr;

EnchantableContext::EnchantableContext(ItemStackBase const& stack) : mPrevious(mCurrent) {
    if (!stack.isNull() && stack.mItem) {
        mItem = stack.mItem.get();
        if (auto component = EnchantableComponent::get(stack)) mValue = component->mValue;
    }

    mCurrent = this;
}

EnchantableContext::~EnchantableContext() { mCurrent = mPrevious; }

std::optional<int> EnchantableContext::value(Item const* item) {
    if (!isEnchantableRuntimeEnabled() || !item || !mCurrent || mCurrent->mItem != item) return std::nullopt;
    return mCurrent->mValue;
}

int readStackEnchantability(Item const* item) {
    if (auto value = EnchantableContext::value(item)) return *value;
    return item ? item->getEnchantValue() : 0;
}

} // namespace companion
