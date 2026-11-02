#include "companion/component/behavior/DamageType/DamageTypeBehavior.h"

#include "companion/component/types/DamageTypeComponent.h"

#include <mc/legacy/ActorUniqueID.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorDamageSource.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/Level.h>

namespace companion {

SharedTypes::Legacy::ActorDamageCause
DamageTypeBehavior::attackCause(Actor const& attacker, SharedTypes::Legacy::ActorDamageCause original) {
    using Cause = SharedTypes::Legacy::ActorDamageCause;
    if (original != Cause::EntityAttack && original != Cause::MaceSmash) return original;

    return DamageTypeComponent::get(attacker.getCarriedItem()).value_or(original);
}

std::unique_ptr<ActorDamageSource> DamageTypeBehavior::replaceSource(Actor& target, ActorDamageSource const& source) {
    using Cause = SharedTypes::Legacy::ActorDamageCause;
    if (!source.isEntitySource() || source.isChildEntitySource()
        || (source.mCause != Cause::EntityAttack && source.mCause != Cause::MaceSmash)) {
        return nullptr;
    }

    auto* attacker = target.getLevel().fetchEntity(source.getEntityUniqueID(), false);
    if (!attacker) return nullptr;

    auto const cause = attackCause(*attacker, source.mCause);
    if (cause == source.mCause) return nullptr;

    auto replaced = source.clone();
    if (replaced) replaced->mCause = cause;

    return replaced;
}

} // namespace companion
