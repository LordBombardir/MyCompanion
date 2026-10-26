#include "companion/component/behavior/ItemName/ItemNameBehavior.h"

#include "companion/component/types/ItemNameComponent.h"
#include "companion/component/util/TextFormatter.h"

namespace companion {

std::optional<std::string> ItemNameBehavior::getName(ItemStackBase const& stack) {
    if (auto const* name = ItemNameComponent::get(stack)) {
        return TextFormatter::toLegacy(*name);
    }

    return std::nullopt;
}

} // namespace companion
