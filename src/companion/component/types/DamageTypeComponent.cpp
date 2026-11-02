#include "companion/component/types/DamageTypeComponent.h"

#include "companion/component/util/DamageCauseId.h"

#include <mc/world/actor/ActorDamageSource.h>

namespace companion {

ll::Expected<CompoundTagVariant> DamageTypeComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_string()) return ll::makeStringError("damage_type: expected a Bedrock damage cause ID");

    auto cause = DamageCauseId::parse(raw.get<StringTag>());
    if (!cause) {
        return ll::makeStringError("damage_type: unknown Bedrock damage cause");
    }

    return CompoundTagVariant{"minecraft:" + ActorDamageSource::lookupCauseName(*cause)};
}

std::optional<SharedTypes::Legacy::ActorDamageCause> DamageTypeComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    return value && value->is_string() ? DamageCauseId::parse(value->get<StringTag>()) : std::nullopt;
}

} // namespace companion
