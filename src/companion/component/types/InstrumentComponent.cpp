#include "companion/component/types/InstrumentComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> InstrumentComponent::normalize(CompoundTagVariant const& raw) const {
    auto parsed = Instrument::parse(raw);
    if (!parsed) return ll::forwardError(parsed.error());

    return parsed->toNbt();
}

std::optional<Instrument> InstrumentComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value) return std::nullopt;

    auto parsed = Instrument::parse(*value);
    return parsed ? std::optional<Instrument>{std::move(*parsed)} : std::nullopt;
}

} // namespace companion
