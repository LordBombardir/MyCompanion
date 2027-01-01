#include "companion/Main.h"
#include "companion/component/behavior/MaxStackSize/ContainerStackLimitGuard.h"
#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <ll/api/memory/Hook.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/BucketItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemDescriptor.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/NetworkItemStackDescriptor.h>

namespace companion {
#ifdef LL_PLAT_C
static void*            sDescriptorStackTarget = nullptr;
static std::atomic_bool sEnabled{false};
#endif

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetMaxStackSizeHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getMaxStackSize,
    uchar,
    ::ItemDescriptor const& descriptor
) {
    if (gActiveItemStack) {
        if (auto const customMax = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return static_cast<uchar>(std::clamp(*customMax, 1, 99));
        }
    }

    return origin(descriptor);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    BucketItemGetMaxStackSizeHook,
    ll::memory::HookPriority::Normal,
    BucketItem,
    &BucketItem::$getMaxStackSize,
    uchar,
    ::ItemDescriptor const& descriptor
) {
    if (gActiveItemStack) {
        if (auto const customMax = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return static_cast<uchar>(std::clamp(*customMax, 1, 99));
        }
    }

    return origin(descriptor);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetMaxStackSizeHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getMaxStackSize,
    uchar
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        return static_cast<uchar>(std::clamp(*size, 1, 99));
    }

    if (gActiveItemStack && (isNull() || mCount <= 0)) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return static_cast<uchar>(std::clamp(*size, 1, 99));
        }
    }

    ActiveItemStackGuard const guard(this);
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseSetHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::set,
    void,
    int inCount
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        if (auto* context = gContainerStackLimitContext;
            context && !context->mConsumed && *size > 64 && inCount == 64 && context->mStack.mCount > 64
            && mItem.get() == context->mStack.mItem.get() && getAuxValue() == context->mStack.getAuxValue()
            && hasSameUserData(context->mStack)) {
            // Undo only SimpleContainer's one-time 64-item truncation of its local copy.
            context->mConsumed = true;
            inCount            = static_cast<int>(context->mStack.mCount);
        }

        if (inCount <= 0) {
            origin(0);
            return;
        }

        int const maxStack = std::clamp(*size, 1, 99);
        int const clamped  = std::min(inCount, maxStack);

        ActiveItemStackGuard const guard(this);
        origin(clamped);

        mCount = static_cast<uchar>(clamped);
        return;
    }

    ActiveItemStackGuard const guard(this);
    origin(inCount);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemActorPostNormalTickHook,
    ll::memory::HookPriority::Normal,
    ItemActor,
    &ItemActor::postNormalTick,
    void
) {
    // Merging queries Item::getMaxStackSize directly, before calling stack.set().
    // Keep a copy alive even if the tick removes or replaces the actor's stack.
    if (!MaxStackSizeComponent::get(mItem)) {
        origin();
        return;
    }

    ItemStack const stack = mItem;

    ActiveItemStackGuard const guard(&stack);
    origin();
}

#ifdef LL_PLAT_C
// Client 26.60 splits stack construction from network-ID assignment. Callers
// either use the constructor directly or go through the wrapper that assigns IDs.
LL_STATIC_HOOK(
    ItemStackFromDescriptorHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDescriptorStackTarget),
    ItemStack*,
    NetworkItemStackDescriptor& descriptor,
    ItemStack*                  storage,
    BlockPalette&               palette
) {
    auto* result = origin(descriptor, storage, palette);
    // Network construction can clamp the count before loading the component NBT.
    // Preserve the server's count once that NBT is available, including net IDs.
    if (sEnabled && result && !result->isNull()) {
        if (auto const size = MaxStackSizeComponent::get(*result)) {
            result->set(std::clamp(static_cast<int>(descriptor.mStackSize), 0, std::clamp(*size, 1, 99)));
        }
    }

    return result;
}
#endif

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsStackableZeroArgsHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    static_cast<bool (ItemStackBase::*)() const>(&ItemStackBase::isStackable),
    bool
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        if (*size <= 1) {
            return false;
        }
        if (isDamageableItem() && isDamaged()) {
            return false;
        }

        return true;
    }

    ActiveItemStackGuard const guard(this);
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsStackableWithOtherHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    static_cast<bool (ItemStackBase::*)(ItemStackBase const&) const>(&ItemStackBase::isStackable),
    bool,
    ItemStackBase const& other
) {
    if (isNull() || mCount <= 0 || other.isNull() || other.mCount <= 0) {
        return false;
    }

    auto const thisSize  = MaxStackSizeComponent::get(*this);
    auto const otherSize = MaxStackSizeComponent::get(other);

    if (thisSize.has_value() || otherSize.has_value()) {
        int const maxThis  = thisSize.value_or(this->getMaxStackSize());
        int const maxOther = otherSize.value_or(other.getMaxStackSize());
        if (maxThis <= 1 || maxOther <= 1) {
            return false;
        }
        if (maxThis != maxOther) {
            return false;
        }
        if (thisSize != otherSize) {
            return false;
        }
        if (mItem.get() != other.mItem.get()) {
            return false;
        }
        if (isDamageableItem() && (isDamaged() || other.isDamaged())) {
            return false;
        }
        if (getAuxValue() != other.getAuxValue()) {
            return false;
        }
        if (!hasSameUserData(other)) {
            return false;
        }
        if (mCanPlaceOnHash != other.mCanPlaceOnHash || mCanDestroyHash != other.mCanDestroyHash) {
            return false;
        }

        return true;
    }

    return origin(other);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsFullStackHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isFullStack,
    bool
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        return mCount >= static_cast<uchar>(std::clamp(*size, 1, 99));
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerCanStackInOffhandHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::canStackInOffhand,
    bool,
    ItemStack const& item
) {
    if (auto const size = MaxStackSizeComponent::get(item)) {
        if (*size <= 1) {
            return false;
        }

        auto const handEquip = getAllHandEquipment();
        if (handEquip.size() > 1 && handEquip[1]) {
            auto const& offhand = *handEquip[1];
            if (offhand.isNull() || offhand.mCount <= 0) {
                return false;
            }

            int const maxStack = std::clamp(*size, 1, 99);
            if (offhand.mCount >= maxStack) {
                return false;
            }
            if (!offhand.isStackable(item)) {
                return false;
            }

            return true;
        }

        return false;
    }

    return origin(item);
}

#ifdef LL_PLAT_C
using ll::memory_literals::operator""_sig;

// TODO: Request MCAPI for the stack constructor used by ItemStack::fromDescriptor and its inlined callers.
static constexpr std::array Hooks{SignatureHook::bind<ItemStackFromDescriptorHook>(
    "network descriptor stack constructor",
    "41 57 41 56 56 57 55 53 48 83 EC 58 4C 89 C7 48 89 D6 48 89 CB 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 50 8B 69 38"_sig,
    sDescriptorStackTarget
)};

ll::Expected<> registerMaxStackItemHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(Hooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterMaxStackItemHooks() {
    sEnabled = false;
    if (!removeSignatureHooks(Hooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove max stack item hooks");
    }
}
#endif

} // namespace companion
