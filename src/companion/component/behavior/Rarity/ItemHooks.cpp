#include "companion/component/types/RarityComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/Rarity.h>
#include <string>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetRarityHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getRarity,
    ::Rarity,
    ItemStackBase const& stack
) {
    if (auto const rarity = RarityComponent::get(stack)) {
        return static_cast<::Rarity>(*rarity);
    }

    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetHoverTextColorHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getHoverTextColor,
    std::string,
    ItemStackBase const& stack
) {
    if (auto const rarity = RarityComponent::get(stack)) {
        switch (*rarity) {
        case Rarity::Common:
            return "\xc2\xa7"
                   "f";
        case Rarity::Uncommon:
            return "\xc2\xa7"
                   "e";
        case Rarity::Rare:
            return "\xc2\xa7"
                   "b";
        case Rarity::Epic:
            return "\xc2\xa7"
                   "d";
        }
    }

    return origin(stack);
}

} // namespace companion
