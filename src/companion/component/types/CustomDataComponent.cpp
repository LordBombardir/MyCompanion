#include "companion/component/types/CustomDataComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> CustomDataComponent::normalize(CompoundTagVariant const& raw) const {
    if (raw.is_object()) {
        return raw;
    }
    if (!raw.is_string()) {
        return ll::makeStringError("expected a compound or a compound SNBT string");
    }

    auto parsed = CompoundTagVariant::parse(raw.get<StringTag>());
    if (!parsed) {
        return ll::forwardError(parsed.error());
    }
    if (!parsed->is_object()) {
        return ll::makeStringError("custom_data SNBT must contain a compound");
    }

    return std::move(*parsed);
}

std::optional<CompoundTag> CustomDataComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    return value && value->is_object() ? std::optional(value->get<CompoundTag>()) : std::nullopt;
}

} // namespace companion
