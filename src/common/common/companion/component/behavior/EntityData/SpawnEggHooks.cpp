#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/component/types/EntityDataComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/ActorDefinitionIdentifier.h>
#include <mc/world/item/ActorPlacerItem.h>
#include <mc/world/item/ItemStack.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

LL_AUTO_TYPE_INSTANCE_HOOK(
    SpawnEggEntityDataIdentifierHook,
    ll::memory::HookPriority::Normal,
    ActorPlacerItem,
    &ActorPlacerItem::$getActorIdentifier,
    ActorDefinitionIdentifier,
    ItemStack const& stack
) {
    if (sEnabled) {
        if (auto const data = EntityDataComponent::get(stack)) return ActorDefinitionIdentifier(data->mId);
    }
    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SpawnEggEntityDataRegionIdentifierHook,
    ll::memory::HookPriority::Normal,
    ActorPlacerItem,
    &ActorPlacerItem::_getActorID,
    ActorDefinitionIdentifier,
    BlockSource& region
) {
    if (sEnabled) {
        if (auto const id = EntityDataSpawnContext::spawnEggId(*this)) return ActorDefinitionIdentifier(*id);
    }
    return origin(region);
}

ll::Expected<> registerSpawnEggHooks() {
    sEnabled = true;
    return {};
}

void unregisterSpawnEggHooks() { sEnabled = false; }

} // namespace companion
