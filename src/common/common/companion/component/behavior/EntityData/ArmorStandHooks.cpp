#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/ArmorStandItem.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/BlockPos.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

LL_AUTO_TYPE_INSTANCE_HOOK(
    ArmorStandEntityDataUseHook,
    ll::memory::HookPriority::Normal,
    ArmorStandItem,
    &ArmorStandItem::$_useOn,
    InteractionResult,
    ItemStack&  item,
    Actor&      actor,
    BlockPos    position,
    uchar       face,
    HandSlot    handSlot,
    Vec3 const& hit
) {
    if (!sEnabled) return origin(item, actor, position, face, handSlot, hit);
    // Native placement can call Item::_useOn directly, bypassing ItemStack::useOn.
    // Retain the component before placement consumes the last item in the stack.
    EntityDataSpawnContext context(
        item,
        &actor,
        actor.isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    auto result = origin(item, actor, position, face, handSlot, hit);

    context.finish();
    return result;
}

ll::Expected<> registerArmorStandPlacementHook() {
    sEnabled = true;
    return {};
}

void unregisterArmorStandPlacementHook() { sEnabled = false; }

} // namespace companion
