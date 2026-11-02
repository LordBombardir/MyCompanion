#include "companion/component/behavior/KineticWeapon/KineticContactContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components/ActorOwnerComponent.h>
#include <mc/entity/systems/DealKineticDamageSystem.h>
#include <mc/world/actor/Actor.h>

namespace companion {

LL_AUTO_STATIC_HOOK(
    KineticDamagePassHook,
    ll::memory::HookPriority::Normal,
    &DealKineticDamageSystem::tryApplyDamageOrEffects,
    void,
    ActorOwnerComponent&        owner,
    DealKineticDamageComponent& component
) {
    KineticContactContext const context(owner.mActor.get(), component);
    origin(owner, component);
}

} // namespace companion
