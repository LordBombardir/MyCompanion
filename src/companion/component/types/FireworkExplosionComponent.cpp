#include "companion/component/types/FireworkExplosionComponent.h"

#include "companion/component/util/ColorUtils.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

ll::Expected<CompoundTagVariant> FireworkExplosionComponent::normalize(CompoundTagVariant const& raw) const {
    auto parsed = FireworkExplosion::parse(raw);
    if (!parsed) return ll::forwardError(parsed.error());

    return CompoundTagVariant{parsed->toNbt()};
}

void FireworkExplosionComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    auto parsed = FireworkExplosion::parse(value);
    if (!parsed) return;

    ItemComponent::apply(stack, value);
    (*stack.mUserData)["FireworksItem"] = parsed->toBedrockNbt();

    auto const* dye  = read(stack, "dyed_color");
    auto const  dyed = dye ? nbt::asInteger(*dye) : std::nullopt;
    auto const  rgb  = dyed ? static_cast<std::uint32_t>(*dyed) : parsed->displayColor();

    (*stack.mUserData)["customColor"] = IntTag{color::opaqueArgb(rgb)};
}

void FireworkExplosionComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    if (!stack.mUserData) return;

    stack.mUserData->mTags.erase("FireworksItem");

    auto const* dye = read(stack, "dyed_color");
    if (dye && nbt::asInteger(*dye)) {
        (*stack.mUserData)["customColor"] =
            IntTag{color::opaqueArgb(static_cast<std::uint32_t>(*nbt::asInteger(*dye)))};
    } else {
        stack.mUserData->mTags.erase("customColor");
    }
}

std::optional<FireworkExplosion> FireworkExplosionComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value) return std::nullopt;

    auto parsed = FireworkExplosion::parse(*value);
    return parsed ? std::optional(std::move(*parsed)) : std::nullopt;
}

std::optional<CompoundTagVariant> FireworkExplosionComponent::readValue(ItemStackBase const& stack) const {
    auto const* native = stack.mUserData ? nbt::find(*stack.mUserData, "FireworksItem") : nullptr;

    auto stored = ItemComponent::readValue(stack);
    if (native && (!stored || !matchesValue(stack, *stored))) {
        return *native;
    }

    return stored;
}

bool FireworkExplosionComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    if (!stack.mUserData) return false;

    auto const* native = nbt::find(*stack.mUserData, "FireworksItem");

    auto wanted = FireworkExplosion::parse(expected);
    if (!native || !native->is_object() || !wanted) return false;

    // Keep the original RGB distinction where it exists; vanilla-created
    // stars have only the Bedrock palette representation to compare.
    if (read(stack, kId)) {
        auto stored = get(stack);
        if (!stored) return false;

        if (stored->toBedrockNbt().equals(native->get<CompoundTag>())
            && !ItemComponent::matchesValue(stack, expected)) {
            return false;
        }
    }

    return wanted->toBedrockNbt().equals(native->get<CompoundTag>());
}

} // namespace companion
