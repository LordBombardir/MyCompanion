#include "companion/component/behavior/ItemName/ItemNameBehavior.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/behavior/Profile/ProfileBehavior.h"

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
    if (auto name = ItemNameBehavior::getName(stack)) {
        return *name;
    }

    if (auto name = LodestoneTrackerBehavior::getName(stack)) return *name;

    if (auto name = ProfileBehavior::getHeadName(stack)) {
        return *name;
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
    if (auto name = ItemNameBehavior::getName(stack)) {
        return Bedrock::Safety::RedactableString(*name);
    }

    if (auto name = LodestoneTrackerBehavior::getName(stack)) return Bedrock::Safety::RedactableString(*name);

    if (auto name = ProfileBehavior::getHeadName(stack)) {
        return Bedrock::Safety::RedactableString(*name);
    }

    return origin(stack);
}

} // namespace companion
