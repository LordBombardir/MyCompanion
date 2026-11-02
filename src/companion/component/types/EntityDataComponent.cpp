#include "companion/component/types/EntityDataComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> EntityDataComponent::normalize(CompoundTagVariant const& raw) const {
    auto data = EntityData::parse(raw);
    if (!data) return ll::forwardError(data.error());

    return CompoundTagVariant{data->toNbt()};
}

std::optional<EntityData> EntityDataComponent::get(ItemStackBase const& stack) {
    auto const* raw = read(stack, kId);
    if (!raw) return std::nullopt;

    auto data = EntityData::parse(*raw);
    return data ? std::optional<EntityData>{std::move(*data)} : std::nullopt;
}

} // namespace companion
