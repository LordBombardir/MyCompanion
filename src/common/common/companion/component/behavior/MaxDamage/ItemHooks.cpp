#include "companion/Main.h"
#include "companion/component/behavior/MaxDamage/MaxDamageHooks.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <limits>
#include <ll/api/memory/Hook.h>
#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/deps/nbt/ShortTag.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

static constexpr short  MaxDamageValue   = std::numeric_limits<short>::max();
static void*            sReadShortTarget = nullptr;
static std::atomic_bool sReadShortEnabled{false};

// Native wear writes a short and breaks the item when that value is greater
// than the maximum. Preserve that path (including Unbreaking and break events)
// with representable values when the requested wear would overflow a short.
class MaxDamageWearOverflowScope final {
public:
    explicit MaxDamageWearOverflowScope(ItemStackBase const& stack) : mStack(stack), mPrevious(mCurrent) {
        mCurrent = this;
    }
    ~MaxDamageWearOverflowScope() { mCurrent = mPrevious; }

    MaxDamageWearOverflowScope(MaxDamageWearOverflowScope const&)            = delete;
    MaxDamageWearOverflowScope& operator=(MaxDamageWearOverflowScope const&) = delete;

    int limitDelta(int delta) {
        if (delta <= 0 || !mStack.mItem) return delta;

        int const room = MaxDamageValue - mStack.getDamageValue();
        if (delta <= room) return delta;

        mOverflow     = true;
        mRebaseDamage = room == 0;
        return std::max(1, room);
    }

    static short limitMaximum(Item const& item, short maximum) {
        auto const* scope = currentFor(item);
        if (scope && scope->mOverflow && maximum == MaxDamageValue) return MaxDamageValue - 1;
        return maximum;
    }

    static bool useSafeStartingDamage(CompoundTag const& data) {
        auto* scope = mCurrent;
        if (!scope || gActiveItemStack != &scope->mStack || !scope->mRebaseDamage
            || scope->mStack.mUserData.get() != &data)
            return false;

        // Only the first native read of the starting damage needs a smaller value.
        // No tag is changed if the native operation skips the wear.
        scope->mRebaseDamage = false;
        return true;
    }

private:
    static MaxDamageWearOverflowScope* currentFor(Item const& item) {
        auto* scope = mCurrent;
        return scope && gActiveItemStack == &scope->mStack && scope->mStack.mItem.get() == &item ? scope : nullptr;
    }

    ItemStackBase const&                                   mStack;
    MaxDamageWearOverflowScope*                            mPrevious;
    bool                                                   mOverflow     = false;
    bool                                                   mRebaseDamage = false;
    inline static thread_local MaxDamageWearOverflowScope* mCurrent      = nullptr;
};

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
    MaxDamageWearOverflowScope wear(*this);
    return origin(wear.limitDelta(deltaDamage), owner);
}

LL_STATIC_HOOK(
    ReadStartingWearDamageHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sReadShortTarget),
    ShortTag const*,
    CompoundTag const&      data,
    std::string_view const& key
) {
    auto const* tag = origin(data, key);
    if (sReadShortEnabled && tag && key == "Damage" && tag->data == MaxDamageValue
        && MaxDamageWearOverflowScope::useSafeStartingDamage(data)) {
        static ShortTag const SafeDamage{MaxDamageValue - 1};
        return &SafeDamage;
    }
    return tag;
}

using ll::memory_literals::operator""_sig;

// TODO: Request a stack-aware starting-damage API. BDS inlines Item::getDamageValue
// in hurtAndBreak; the native short-tag lookup retains the compound and exact key.
static constexpr std::array Hooks{SignatureHook::bind<ReadStartingWearDamageHook>(
    "short-tag lookup in ItemStackBase::hurtAndBreak",
    "41 57 41 56 41 55 41 54 56 57 53 48 83 EC 20 48 89 D6 4C 8B 71 08 4D 8B 7E 08 41 80 7F 19 00 4C 89 F3 74 ?? 80 7B 19 00 74 ?? 31 C0 E9 ?? ?? ?? ?? 48 8B 3E 4C 8B 66 08 4C 89 F3 EB ?? 0F 1F 00 49 8B 57 20 4D 8B 6F 30 4D 39 E5 4D 89 E0 4D 0F 42 C5 48 89 F9 E8 ?? ?? ?? ?? 31 C9 4D 39 EC 0F 97 C1 31 D2 85 C0 0F 9F C2 0F 45 CA 84 C9 49 0F 44 DF 0F B6 C1 C1 E0 04 4D 8B 3C 07 41 80 7F 19 00 75 ?? 49 83 7F 38 10 73 ?? 49 8D 57 20 EB ?? 48 8B 7B 30 48 83 7B 38 10 72 ?? 48 8B 53 20 EB ?? 48 8D 53 20 48 8B 0E 48 8B 76 08 48 39 F7 49 89 F0 4C 0F 42 C7 E8 ?? ?? ?? ?? 31 C9 48 39 FE 0F 92 C1 31 D2 85 C0 0F 98 C2 0F 45 CA 31 C0 4C 39 F3 74 ?? 84 C9 75 ?? 48 8D 4B 40 31 C0 80 7B 68 03"_sig,
    sReadShortTarget
)};

ll::Expected<> registerMaxDamageHooks() {
    if (sReadShortEnabled) return {};
    if (auto result = installSignatureHooks(Hooks); !result) return result;
    sReadShortEnabled = true;
    return {};
}

void unregisterMaxDamageHooks() {
    sReadShortEnabled = false;
    if (!removeSignatureHooks(Hooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove max damage hooks");
    }
}

LL_AUTO_TYPE_INSTANCE_HOOK(ItemGetMaxDamageHook, ll::memory::HookPriority::Normal, Item, &Item::$getMaxDamage, short) {
    if (gActiveItemStack && gActiveItemStack->mItem.get() == this) {
        if (auto const customMax = MaxDamageComponent::get(*gActiveItemStack)) {
            return MaxDamageWearOverflowScope::limitMaximum(
                *this,
                static_cast<short>(std::clamp(*customMax, 1, 32767))
            );
        }
    }

    return MaxDamageWearOverflowScope::limitMaximum(*this, origin());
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
            return MaxDamageWearOverflowScope::limitMaximum(
                *this,
                static_cast<short>(std::clamp(*customMax, 1, 32767))
            );
        }
    }

    return MaxDamageWearOverflowScope::limitMaximum(*this, origin());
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
