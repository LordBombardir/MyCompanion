#include "companion/component/behavior/DamageResistant/DamageResistantBehavior.h"

#include "companion/component/types/DamageResistantComponent.h"

namespace companion {

bool DamageResistantBehavior::protects(ItemStackBase const& item, ActorDamageSource const& source) {
    auto const resistance = DamageResistantComponent::get(item);
    return resistance && resistance->matches(source);
}

} // namespace companion
