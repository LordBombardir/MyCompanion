#include "companion/component/types/MaxDamageComponent.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"
#include <algorithm>
#include <limits>
#include <ll/api/memory/Hook.h>
#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {
namespace {

constexpr short kMaxDamageValue = std::numeric_limits<short>::max();

// Native wear writes a short and breaks the item when that value is greater
// than the maximum. Preserve that path (including Unbreaking and break events)
// with representable values when the requested wear would overflow a short.
class WearOverflowScope final {
public:
    explicit WearOverflowScope(ItemStackBase const& stack) : mStack(stack), mPrevious(mCurrent) { mCurrent = this; }
    ~WearOverflowScope() { mCurrent = mPrevious; }

    WearOverflowScope(WearOverflowScope const&)            = delete;
    WearOverflowScope& operator=(WearOverflowScope const&) = delete;

    int limitDelta(int delta) {
        if (delta <= 0 || !mStack.mItem) return delta;

        int const room = kMaxDamageValue - mStack.getDamageValue();
        if (delta <= room) return delta;

        mOverflow     = true;
        mRebaseDamage = room == 0;
        return std::max(1, room);
    }

    static short limitMaximum(Item const& item, short maximum) {
        auto const* scope = currentFor(item);
        if (scope && scope->mOverflow && maximum == kMaxDamageValue) return kMaxDamageValue - 1;
        return maximum;
    }

    static bool useSafeStartingDamage(Item const& item, CompoundTag const* data) {
        auto* scope = currentFor(item);
        if (!scope || !scope->mRebaseDamage || scope->mStack.mUserData.get() != data) return false;

        // Only the first native read of the starting damage needs a smaller value.
        // No tag is changed if the native operation skips the wear.
        scope->mRebaseDamage = false;
        return true;
    }

private:
    static WearOverflowScope* currentFor(Item const& item) {
        auto* scope = mCurrent;
        return scope && gActiveItemStack == &scope->mStack && scope->mStack.mItem.get() == &item ? scope : nullptr;
    }

    ItemStackBase const&                          mStack;
    WearOverflowScope*                            mPrevious;
    bool                                          mOverflow     = false;
    bool                                          mRebaseDamage = false;
    inline static thread_local WearOverflowScope* mCurrent      = nullptr;
};

} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseHurtAndBreakHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::hurtAndBreak,
    bool,
    int    deltaDamage,
    Actor* owner
) {
    ActiveItemStackGuard const guard(this);
    WearOverflowScope          wear(*this);
    return origin(wear.limitDelta(deltaDamage), owner);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetStartingWearDamageHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::getDamageValue,
    short,
    CompoundTag const* data
) {
    if (WearOverflowScope::useSafeStartingDamage(*this, data)) return kMaxDamageValue - 1;
    return origin(data);
}

LL_AUTO_TYPE_INSTANCE_HOOK(ItemGetMaxDamageHook, ll::memory::HookPriority::Normal, Item, &Item::$getMaxDamage, short) {
    if (gActiveItemStack && gActiveItemStack->mItem.get() == this) {
        if (auto const customMax = MaxDamageComponent::get(*gActiveItemStack)) {
            return WearOverflowScope::limitMaximum(*this, static_cast<short>(std::clamp(*customMax, 1, 32767)));
        }
    }

    return WearOverflowScope::limitMaximum(*this, origin());
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemGetMaxDamageHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$getMaxDamage,
    short
) {
    if (gActiveItemStack && gActiveItemStack->mItem.get() == static_cast<Item const*>(this)) {
        if (auto const customMax = MaxDamageComponent::get(*gActiveItemStack)) {
            return WearOverflowScope::limitMaximum(*this, static_cast<short>(std::clamp(*customMax, 1, 32767)));
        }
    }

    return WearOverflowScope::limitMaximum(*this, origin());
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsDamageableItemHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isDamageableItem,
    bool
) {
    if (MaxDamageComponent::get(*this).has_value()) {
        if (mUserData) {
            if (auto const* tag = mUserData->get("Unbreakable")) {
                if (tag->getId() == Tag::Type::Byte && static_cast<ByteTag const*>(tag)->data != 0) {
                    return false;
                }
                if (tag->getId() == Tag::Type::Int && static_cast<IntTag const*>(tag)->data != 0) {
                    return false;
                }
            }
        }
        return true;
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsDamagedHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isDamaged,
    bool
) {
    if (MaxDamageComponent::get(*this).has_value()) {
        if (!isDamageableItem()) {
            return false;
        }
        return getDamageValue() > 0;
    }

    return origin();
}

} // namespace companion
