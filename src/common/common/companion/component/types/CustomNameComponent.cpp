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

std::optional<std::string> CustomNameComponent::get(ItemStackBase const& stack) {
    if (!stack.mUserData) {
        return std::nullopt;
    }

    auto const* display = nbt::find(*stack.mUserData, "display");
    if (!display || !display->is_object()) {
        return std::nullopt;
    }

    auto const* name = nbt::find(display->get<CompoundTag>(), "Name");
    if (!name || !name->is_string()) {
        return std::nullopt;
    }

    return stack.getCustomName();
}

std::optional<CompoundTagVariant> CustomNameComponent::readValue(ItemStackBase const& stack) const {
    if (auto name = get(stack)) {
        return CompoundTagVariant{std::move(*name)};
    }

    return ItemComponent::readValue(stack);
}

bool CustomNameComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto name = get(stack);
    return name && *name == TextFormatter::toLegacy(expected);
}

} // namespace companion
