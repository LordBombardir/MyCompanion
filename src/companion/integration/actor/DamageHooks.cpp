#include "companion/component/behavior/DamageType/DamageTypeBehavior.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorDamageSource.h>
#include <mc/world/actor/ActorHurtResult.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorDamageComponentsHook,
    ll::memory::HookPriority::Normal,
    Actor,
    &Actor::hurt,
    ActorHurtResult,
    ActorDamageSource const& source,
    float                    damage,
    HurtParameters const&    parameters
) {
    auto replaced = DamageTypeBehavior::replaceSource(*this, source);
    return origin(replaced ? *replaced : source, damage, parameters);
}

// Melee attack bodies inline Actor::hurt. Select the cause before the native
// source is constructed, so immunity, armor and effects see the same cause.
LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerAttackDamageTypeHook,
    ll::memory::HookPriority::Normal,
    Player,
    (static_cast<ActorHurtResult (Player::*)(
         Actor&,
         SharedTypes::Legacy::ActorDamageCause const&,
         Player::AttackParameters const&
     )>(&Player::attack)),
    ActorHurtResult,
    Actor&                                       target,
    SharedTypes::Legacy::ActorDamageCause const& cause,
    Player::AttackParameters const&              parameters
) {
    auto const effective = DamageTypeBehavior::attackCause(*this, cause);
    return origin(target, effective, parameters);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobAttackDamageTypeHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::$doHurtTarget,
    ActorHurtResult,
    Actor*                                       target,
    SharedTypes::Legacy::ActorDamageCause const& cause
) {
    auto const effective = DamageTypeBehavior::attackCause(*this, cause);
    return origin(target, effective);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorAttackDamageTypeHook,
    ll::memory::HookPriority::Normal,
    Actor,
    &Actor::$attack,
    ActorHurtResult,
    Actor&                                       target,
    SharedTypes::Legacy::ActorDamageCause const& cause
) {
    auto const effective = DamageTypeBehavior::attackCause(*this, cause);
    return origin(target, effective);
}

} // namespace companion
