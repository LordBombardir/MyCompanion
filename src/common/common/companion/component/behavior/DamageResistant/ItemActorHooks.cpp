#include "companion/component/behavior/DamageResistant/DamageResistantBehavior.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/actor/ActorHurtResult.h>
#include <mc/world/actor/item/ItemActor.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    DamageResistantItemActorHurtHook,
    ll::memory::HookPriority::Normal,
    ItemActor,
    &ItemActor::$_hurt,
    ActorHurtResult,
    ActorDamageSource const& source,
    float                    damage,
    HurtParameters const&    parameters
) {
    if (DamageResistantBehavior::protects(mItem, source)) {
        ActorHurtResult result{};
        result.mType                 = ActorHurtResult::Type::NotHurt;
        result.mShouldAllowKnockback = false;
        return result;
    }

    return origin(source, damage, parameters);
}

} // namespace companion
