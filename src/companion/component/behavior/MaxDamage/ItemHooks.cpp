#include "companion/component/types/MaxDamageComponent.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"
#include <algorithm>
#include <ll/api/memory/Hook.h>
#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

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
    return origin(deltaDamage, owner);
}

LL_AUTO_TYPE_INSTANCE_HOOK(ItemGetMaxDamageHook, ll::memory::HookPriority::Normal, Item, &Item::$getMaxDamage, short) {
    if (gActiveItemStack && gActiveItemStack->mItem.get() == this) {
        if (auto const customMax = MaxDamageComponent::get(*gActiveItemStack)) {
            return static_cast<short>(std::clamp(*customMax, 1, 32767));
        }
    }

    return origin();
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
            return static_cast<short>(std::clamp(*customMax, 1, 32767));
        }
    }

    return origin();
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
