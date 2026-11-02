#include "companion/component/types/KineticWeaponComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> KineticWeaponComponent::normalize(CompoundTagVariant const& raw) const {
    auto parsed = KineticWeapon::parse(raw);
    if (!parsed) return ll::forwardError(parsed.error());

    return CompoundTagVariant{parsed->toNbt()};
}

std::optional<KineticWeapon> KineticWeaponComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value) return std::nullopt;

    auto parsed = KineticWeapon::parse(*value);
    return parsed ? std::optional<KineticWeapon>{std::move(*parsed)} : std::nullopt;
}

} // namespace companion
