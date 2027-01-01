#include "companion/component/behavior/Consumable/ConsumablePickupContext.h"

#include "companion/component/types/ConsumableComponent.h"
#include "companion/component/types/FoodComponent.h"

#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorType.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ItemTagDescriptor.h>

#include <utility>

namespace companion {

thread_local ConsumablePickupContext* ConsumablePickupContext::mCurrent = nullptr;

ConsumablePickupContext::ConsumablePickupContext(Actor const& owner)
: mOwner(&owner),
  mOwnerRef(owner.getEntityContext().getWeakRef()),
  mPrevious(mCurrent) {
    mCurrent = this;
}

ConsumablePickupContext::~ConsumablePickupContext() { mCurrent = mPrevious; }

bool ConsumablePickupContext::isActive() const {
    auto const owner = mOwnerRef.tryUnwrap();
    return owner && &*owner == mOwner && !owner->mRemoved && !owner->isClientSide() && owner->isAlive()
        && owner->getEntityTypeId() == ActorType::Fox;
}

bool ConsumablePickupContext::isCustomFood(ItemStackBase const& stack) {
    return mCurrent && mCurrent->isActive() && !stack.isNull() && FoodComponent::get(stack)
        && ConsumableComponent::get(stack);
}

void ConsumablePickupContext::record(ItemDescriptor const& descriptor, bool customFood) {
    if (!mCurrent) return;
    mCurrent->mPendingDescriptor = customFood && mCurrent->isActive() ? descriptor.mImpl.get() : nullptr;
}

bool ConsumablePickupContext::matchesFood(ItemDescriptor const& rule, ItemDescriptor const& candidate) {
    if (!mCurrent) return false;

    // Native shareable lookups build a stack descriptor, compare it once, then
    // destroy it. Consume the record at the first comparison, including a miss:
    // neither a later allocation at the same address nor another tag can inherit it.
    auto const* pending = std::exchange(mCurrent->mPendingDescriptor, nullptr);
    if (!pending || pending != candidate.mImpl.get() || !mCurrent->isActive()) return false;

    auto const* impl = rule.mImpl.get();
    if (!impl || impl->getType() != ItemDescriptor::InternalType::ItemTag) return false;

    auto const& tag = static_cast<ItemTagDescriptor const&>(*impl);
    return tag.mItemTag->getString() == "minecraft:is_food";
}

} // namespace companion
