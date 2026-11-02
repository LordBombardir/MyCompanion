#pragma once

#include <mc/deps/shared_types/legacy/actor/ActorDamageCause.h>
#include <memory>

class Actor;
class ActorDamageSource;

namespace companion {

class DamageTypeBehavior final {
public:
    [[nodiscard]] static SharedTypes::Legacy::ActorDamageCause
    attackCause(Actor const& attacker, SharedTypes::Legacy::ActorDamageCause original);

    [[nodiscard]] static std::unique_ptr<ActorDamageSource>
    replaceSource(Actor& target, ActorDamageSource const& source);
};

} // namespace companion
