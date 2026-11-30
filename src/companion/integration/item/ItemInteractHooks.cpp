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
    Vec3 const& location,
    HandSlot    hand
) {
    auto const& item = getItemInHandSlot(hand);
    EntityDataSpawnContext
        entityData(item, this, isClientSide(), &actor, EntityDataSpawnContext::ApplicationPoint::OperationComplete);
    FoodContext const food(item);

    if (auto const equipped = EquippableBehavior::tryInteract(*this, actor, hand)) {
        return *equipped;
    }

    auto const result = origin(actor, location, hand);

    entityData.finish();
    return result;
}

} // namespace companion
