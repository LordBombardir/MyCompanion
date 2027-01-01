#include "companion/component/behavior/Instrument/InstrumentBehavior.h"

#include "companion/component/behavior/Instrument/InstrumentUseContext.h"
#include "companion/component/types/InstrumentComponent.h"

#include <mc/world/item/ItemStack.h>

namespace companion {

std::optional<int> InstrumentBehavior::durationOverride(Item const& item, ItemStack const& stack) {
    if (stack.isNull() || stack.mItem.get() != &item) return std::nullopt;
    if (auto duration = InstrumentUseContext::durationOverride(stack)) return duration;

    // Outside the native use scope, only the built-in horn has instrument use.
    // An arbitrary item's animation or definition is never changed into a horn.
    auto const name = stack.getRawNameId();
    if (name != "goat_horn" && name != "minecraft:goat_horn") return std::nullopt;

    auto const config = InstrumentComponent::get(stack);
    return config ? std::optional<int>{config->durationTicks()} : std::nullopt;
}

} // namespace companion
