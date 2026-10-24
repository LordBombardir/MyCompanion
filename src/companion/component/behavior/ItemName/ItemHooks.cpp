#include "companion/component/types/ItemNameComponent.h"
#include "companion/component/util/TextFormatter.h"

#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <string>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemBuildDescriptionNameHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$buildDescriptionName,
    std::string,
    ItemStackBase const& stack
) {
    if (auto const* nameTag = ItemNameComponent::get(stack)) {
        return TextFormatter::toLegacy(*nameTag);
    }

    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemBuildRedactedDescriptionNameHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$buildRedactedDescriptionName,
    Bedrock::Safety::RedactableString const,
    ItemStackBase const& stack
) {
    if (auto const* nameTag = ItemNameComponent::get(stack)) {
        return Bedrock::Safety::RedactableString(TextFormatter::toLegacy(*nameTag));
    }

    return origin(stack);
}

} // namespace companion
