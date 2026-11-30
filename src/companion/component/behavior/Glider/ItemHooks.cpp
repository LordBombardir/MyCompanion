#include "companion/component/behavior/Glider/GliderHooks.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemInstance.h>

#include <array>

namespace companion {
namespace {
void* sFlyTarget = nullptr;
}

LL_STATIC_HOOK(
    ItemIsFlyEnabledHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sFlyTarget),
    bool,
    ItemInstance const& item
) {
    if (origin(item)) {
        return true;
    }

    if (isGliderRuntimeEnabled() && !item.isNull() && item.mCount > 0 && item.mItem && GliderComponent::has(item)) {
        if (!item.isDamageableItem()) {
            return true;
        }

        short const maxDamage = static_cast<short>(MaxDamageComponent::get(item).value_or(item.mItem->getMaxDamage()));
        return item.getDamageValue() < maxDamage - 1;
    }

    return false;
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for Item::isFlyEnabled.
constexpr std::array kHooks{SignatureHook::bind<ItemIsFlyEnabledHook>(
    "Item::isFlyEnabled",
    "55 56 57 53 48 81 EC D8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 50 FE FF FF FF 48 89 CF 48 8D 75 40"_sig,
    sFlyTarget
)};
} // namespace

ll::Expected<> registerGliderItemHook() { return installSignatureHooks(kHooks); }
void           unregisterGliderItemHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
