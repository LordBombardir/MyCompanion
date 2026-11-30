#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemGroup.h>
#include <mc/world/item/ItemInstance.h>

namespace companion {

namespace {
void* sItemGroupCtorTarget = nullptr;
} // namespace

LL_STATIC_HOOK(
    ItemGroupCtorHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sItemGroupCtorTarget),
    void*,
    ItemGroup&          group,
    ItemInstance const& item,
    int                 count
) {
    ActiveItemStackGuard const guard(&item);

    auto* result = origin(group, item, count);
    if (auto const size = MaxStackSizeComponent::get(item)) {
        group.mStackSize = std::clamp(count, 0, std::clamp(*size, 1, 99));
    }

    return result;
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for ItemGroup::ItemGroup(ItemInstance const&, int).
constexpr std::array kHooks{SignatureHook::bind<ItemGroupCtorHook>(
    "ItemGroup::ItemGroup(ItemInstance const&, int)",
    "55 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 44 89 C6 48 89 D7 48 89 CB E8 ?? ?? ?? ??"_sig,
    sItemGroupCtorTarget
)};
} // namespace

ll::Expected<> registerItemGroupHook() { return installSignatureHooks(kHooks); }

void unregisterItemGroupHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
