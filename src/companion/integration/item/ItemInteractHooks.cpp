#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/Food/FoodContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerInteractHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::interact,
    InteractionResult,
    Actor&      actor,
    Vec3 const& location
) {
    EntityDataSpawnContext entityData(
        getSelectedItem(),
        this,
        isClientSide(),
        &actor,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    FoodContext const food(getSelectedItem());

    if (auto const equipped = EquippableBehavior::tryInteract(*this, actor)) {
        return *equipped;
    }

    auto const result = origin(actor, location);

    entityData.finish();
    return result;
}

} // namespace companion
