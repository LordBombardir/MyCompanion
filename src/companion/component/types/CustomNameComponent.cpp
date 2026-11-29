#include "companion/component/types/CustomNameComponent.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/TextFormatter.h"

#include <mc/safety/RedactableString.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

void CustomNameComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    stack.setCustomName(Bedrock::Safety::RedactableString{TextFormatter::toLegacy(value)});
}

void CustomNameComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    stack.resetHoverName();
}

std::optional<CompoundTagVariant> CustomNameComponent::readValue(ItemStackBase const& stack) const {
    if (stack.mUserData) {
        auto const* display = nbt::find(*stack.mUserData, "display");
        if (display && display->is_object()) {
            auto const* name = nbt::find(display->get<CompoundTag>(), "Name");
            if (name && name->is_string()) {
                return CompoundTagVariant{stack.getCustomName()};
            }
        }
    }

    return ItemComponent::readValue(stack);
}

bool CustomNameComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    if (!stack.mUserData) return false;

    auto const* display = nbt::find(*stack.mUserData, "display");
    if (!display || !display->is_object()) return false;

    auto const* name = nbt::find(display->get<CompoundTag>(), "Name");
    return name && name->is_string() && stack.getCustomName() == TextFormatter::toLegacy(expected);
}

} // namespace companion
