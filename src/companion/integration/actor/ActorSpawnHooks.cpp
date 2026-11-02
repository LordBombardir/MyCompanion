#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorFactory.h>
#include <mc/world/level/AddActorEntityProxy.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    LevelAddEntityComponentsHook,
    ll::memory::HookPriority::Normal,
    Level,
    &Level::$addEntity,
    Actor*,
    BlockSource&            region,
    OwnerPtr<EntityContext> entity
) {
    auto* result = origin(region, std::move(entity));

    // The dimension overload of ActorManager::addActorEntity need not call the
    // exported AddActorEntityProxy::reloadActor. A successful add is also ready.
    if (result) EntityDataSpawnContext::applyPending(*result);
    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorFactoryCreateComponentsHook,
    ll::memory::HookPriority::Normal,
    ActorFactory,
    &ActorFactory::createActor,
    OwnerPtr<EntityContext>,
    std::string const&               method,
    ActorDefinitionIdentifier const& identifier,
    Actor*                           spawner,
    Vec3 const&                      position,
    Vec2 const&                      rotation
) {
    auto entity = origin(method, identifier, spawner, position, rotation);
    if (entity) {
        if (auto* actor = Actor::tryGetFromEntity(*entity, false)) {
            EntityDataSpawnContext::markCreated(*actor, spawner);
        }
    }

    return entity;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorFactorySpawnComponentsHook,
    ll::memory::HookPriority::Normal,
    ActorFactory,
    &ActorFactory::createSpawnedActor,
    OwnerPtr<EntityContext>,
    ActorDefinitionIdentifier const& identifier,
    Actor*                           spawner,
    Vec3 const&                      position,
    Vec2 const&                      rotation
) {
    auto entity = origin(identifier, spawner, position, rotation);
    if (entity) {
        if (auto* actor = Actor::tryGetFromEntity(*entity, false)) {
            EntityDataSpawnContext::markCreated(*actor, spawner);
        }
    }

    return entity;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorFactoryBornComponentsHook,
    ll::memory::HookPriority::Normal,
    ActorFactory,
    (static_cast<OwnerPtr<EntityContext> (ActorFactory::*)(ActorDefinitionIdentifier const&, Actor*)>(
        &ActorFactory::createBornActor
    )),
    OwnerPtr<EntityContext>,
    ActorDefinitionIdentifier const& identifier,
    Actor*                           parent
) {
    auto entity = origin(identifier, parent);
    if (entity) {
        if (auto* actor = Actor::tryGetFromEntity(*entity, false)) {
            EntityDataSpawnContext::markCreated(*actor, parent);
        }
    }

    return entity;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SpawnReloadComponentsHook,
    ll::memory::HookPriority::Normal,
    AddActorEntityProxy,
    &AddActorEntityProxy::$reloadActor,
    void,
    Actor& actor
) {
    origin(actor);
    EntityDataSpawnContext::applyPending(actor);
}

} // namespace companion
