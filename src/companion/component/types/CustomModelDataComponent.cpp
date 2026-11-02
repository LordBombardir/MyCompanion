#include "companion/component/types/CustomModelDataComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> CustomModelDataComponent::normalize(CompoundTagVariant const& raw) const {
    auto parsed = CustomModelData::parse(raw);
    if (!parsed) return ll::forwardError(parsed.error());

    return CompoundTagVariant{parsed->toNbt()};
}

std::optional<CustomModelData> CustomModelDataComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value) return std::nullopt;

    auto parsed = CustomModelData::parse(*value);
    return parsed ? std::optional<CustomModelData>{std::move(*parsed)} : std::nullopt;
}

} // namespace companion
