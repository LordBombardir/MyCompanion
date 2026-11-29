#include "companion/component/types/DyedColorComponent.h"

#include "companion/component/types/FireworkExplosionComponent.h"
#include "companion/component/util/ColorUtils.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

ll::Expected<CompoundTagVariant> DyedColorComponent::normalize(CompoundTagVariant const& raw) const {
    auto rgb = color::normalizeRgb(raw);
    if (!rgb) {
        return ll::forwardError(rgb.error());
    }

    return CompoundTagVariant{IntTag{static_cast<int>(*rgb)}};
}

void DyedColorComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    ItemComponent::apply(stack, value);
    auto const rgb = static_cast<std::uint32_t>(*nbt::asInteger(value));

    (*stack.mUserData)["customColor"] = IntTag{color::opaqueArgb(rgb)};
}

void DyedColorComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    if (stack.mUserData) {
        if (auto explosion = FireworkExplosionComponent::get(stack)) {
            (*stack.mUserData)["customColor"] = IntTag{color::opaqueArgb(explosion->displayColor())};
        } else {
            stack.mUserData->mTags.erase("customColor");
        }
    }
}

std::optional<std::uint32_t> DyedColorComponent::get(ItemStackBase const& stack) {
    if (!stack.mUserData) {
        return std::nullopt;
    }

    auto const* raw = nbt::find(*stack.mUserData, "customColor");

    auto number = raw ? nbt::asInteger(*raw) : std::nullopt;
    return number ? std::optional(static_cast<std::uint32_t>(*number) & 0xFFFFFFu) : std::nullopt;
}

std::optional<CompoundTagVariant> DyedColorComponent::readValue(ItemStackBase const& stack) const {
    if (auto const rgb = get(stack)) {
        return CompoundTagVariant{IntTag{static_cast<int>(*rgb)}};
    }

    return ItemComponent::readValue(stack);
}

bool DyedColorComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto wanted = nbt::asInteger(expected);
    auto actual = get(stack);
    return wanted && actual && *wanted == *actual;
}

} // namespace companion
