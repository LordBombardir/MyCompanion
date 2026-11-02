#pragma once

class ActorDamageSource;
class ItemStackBase;

namespace companion {

class DamageResistantBehavior final {
public:
    [[nodiscard]] static bool protects(ItemStackBase const& item, ActorDamageSource const& source);
};

} // namespace companion
