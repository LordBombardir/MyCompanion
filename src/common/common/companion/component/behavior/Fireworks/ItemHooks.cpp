#include "companion/component/ComponentStorage.h"
#include "companion/component/types/FireworksComponent.h"
#include "companion/integration/item/FireworkHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/FireworksItem.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

using FireworksInitStackFn    = ItemStack const& (*)(ItemStack&, std::vector<ItemStack> const&, int);
using FireworksInitInstanceFn = ItemInstance const& (*)(ItemInstance&, std::vector<ItemInstance> const&, int);

// Native rocket initialization replaces user data in both command item types.
// Keep the complete source tag, including any other explicitly supplied data.
template <class Item, class Initialize>
static Item const& initialize(Item& item, Initialize&& native) {
    auto const* value = ComponentStorage::get(item, FireworksComponent::Id);

    std::optional<CompoundTagVariant> component;
    std::unique_ptr<CompoundTag>      saved;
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

LL_AUTO_TYPE_STATIC_HOOK(
    FireworksStackInitializationHook,
    ll::memory::HookPriority::Normal,
    FireworksItem,
    static_cast<FireworksInitStackFn>(&FireworksItem::initFireworksRocketItem),
    ItemStack const&,
    ItemStack&                    item,
    std::vector<ItemStack> const& stars,
    int                           flight
) {
    return initialize(item, [&]() -> ItemStack const& { return origin(item, stars, flight); });
}

LL_AUTO_TYPE_STATIC_HOOK(
    FireworksInstanceInitializationHook,
    ll::memory::HookPriority::Normal,
    FireworksItem,
    static_cast<FireworksInitInstanceFn>(&FireworksItem::initFireworksRocketItem),
    ItemInstance const&,
    ItemInstance&                    item,
    std::vector<ItemInstance> const& stars,
    int                              flight
) {
    return initialize(item, [&]() -> ItemInstance const& { return origin(item, stars, flight); });
}

} // namespace companion
