#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"

#include "companion/component/types/LodestoneTrackerComponent.h"

#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

std::optional<std::string> LodestoneTrackerBehavior::getName(ItemStackBase const& stack) {
    if (!LodestoneTrackerComponent::get(stack) || !isCompass(stack)) return std::nullopt;

    // Ask the native item for its localized base name. No translation key is
    // guessed, and the source stack and its custom name remain untouched.
    ItemStack native;
    native.reinit("minecraft:lodestone_compass", 1, 0);

    if (native.isNull() || !native.mItem) return std::nullopt;
    return native.mItem->buildDescriptionName(native);
}

} // namespace companion
