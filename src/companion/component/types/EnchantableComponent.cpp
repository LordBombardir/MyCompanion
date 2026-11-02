#include "companion/component/types/EnchantableComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <limits>

namespace companion {

namespace {

ll::Expected<int> parseValue(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("enchantable: expected a compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "value") return ll::makeStringError("enchantable: unknown field " + key);
    }

    auto const* value = nbt::find(tag, "value");
    if (!value || !value->is_number_integer()) {
        return ll::makeStringError("enchantable.value: a positive integer is required");
    }

    return nbt::toInt(*value, "enchantable.value", 1, std::numeric_limits<int>::max());
}

} // namespace

ll::Expected<CompoundTagVariant> EnchantableComponent::normalize(CompoundTagVariant const& raw) const {
    auto value = parseValue(raw);
    if (!value) return ll::forwardError(value.error());

    CompoundTag result;
    result["value"] = *value;
    return CompoundTagVariant{std::move(result)};
}

std::optional<Enchantable> EnchantableComponent::get(ItemStackBase const& stack) {
    auto const* raw = read(stack, kId);
    if (!raw) return std::nullopt;

    auto value = parseValue(*raw);
    return value ? std::optional<Enchantable>{Enchantable{*value}} : std::nullopt;
}

} // namespace companion
