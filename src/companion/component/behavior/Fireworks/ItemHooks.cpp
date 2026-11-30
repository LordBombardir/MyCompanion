#include "companion/component/ComponentStorage.h"
#include "companion/component/types/FireworksComponent.h"
#include "companion/integration/item/FireworkHooks.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/FireworksItem.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

void*            sStackTarget    = nullptr;
void*            sInstanceTarget = nullptr;
std::atomic_bool sEnabled{false};

// Native rocket initialization replaces user data in both command item types.
// Keep the complete source tag, including any other explicitly supplied data.
template <class Item, class Initialize>
Item const& initialize(Item& item, Initialize&& native) {
    auto const* value = ComponentStorage::get(item, FireworksComponent::kId);

    std::optional<CompoundTagVariant> component;

    std::unique_ptr<CompoundTag> saved;
    if (value && item.mUserData) {
        component.emplace(*value);
        saved = std::make_unique<CompoundTag>(*item.mUserData);
    }

    auto const& result = native();
    if (saved) {
        item.setUserData(std::move(saved));
        FireworksComponent{}.apply(item, *component);
    }

    return result;
}

} // namespace

LL_STATIC_HOOK(
    FireworksStackInitializationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sStackTarget),
    ItemStack const&,
    ItemStack&                    item,
    std::vector<ItemStack> const& stars,
    int                           flight
) {
    if (!sEnabled) return origin(item, stars, flight);
    return initialize(item, [&]() -> ItemStack const& { return origin(item, stars, flight); });
}

LL_STATIC_HOOK(
    FireworksInstanceInitializationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sInstanceTarget),
    ItemInstance const&,
    ItemInstance&                    item,
    std::vector<ItemInstance> const& stars,
    int                              flight
) {
    if (!sEnabled) return origin(item, stars, flight);
    return initialize(item, [&]() -> ItemInstance const& { return origin(item, stars, flight); });
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for both FireworksItem::initFireworksRocketItem overloads.
constexpr std::array kHooks{
    SignatureHook::bind<FireworksStackInitializationHook>(
        "FireworksItem::initFireworksRocketItem(ItemStack)",
#ifdef LL_PLAT_C
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 45 89 C7 49 89 D6 48 89 4D 30 48 8B 0D 31 2A 79 0A"_sig,
#else
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 45 89 C7 49 89 D6 48 89 4D 30 48 8B 0D A9 61 11 0A"_sig,
#endif
        sStackTarget
    ),
    SignatureHook::bind<FireworksInstanceInitializationHook>(
        "FireworksItem::initFireworksRocketItem(ItemInstance)",
#ifdef LL_PLAT_C
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 45 89 C7 49 89 D6 48 89 4D 30 48 8B 0D 61 31 79 0A"_sig,
#else
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 45 89 C7 49 89 D6 48 89 4D 30 48 8B 0D D9 68 11 0A"_sig,
#endif
        sInstanceTarget
    ),
};
} // namespace

ll::Expected<> registerFireworksHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterFireworksHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
