#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorFactory.h>
#include <mc/world/level/AddActorEntityProxy.h>
#include <mc/world/level/Level.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sBornTarget   = nullptr;
void*            sReloadTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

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

LL_STATIC_HOOK(
    ActorFactoryBornComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBornTarget),
    OwnerPtr<EntityContext>*,
    ActorFactory&                    factory,
    OwnerPtr<EntityContext>*         storage,
    ActorDefinitionIdentifier const& identifier,
    Actor*                           parent
) {
    auto* entity = origin(factory, storage, identifier, parent);
    if (sEnabled && *entity) {
        if (auto* actor = Actor::tryGetFromEntity(**entity, false)) {
            EntityDataSpawnContext::markCreated(*actor, parent);
        }
    }

    return entity;
}

LL_STATIC_HOOK(
    SpawnReloadComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sReloadTarget),
    void,
    AddActorEntityProxy& proxy,
    Actor&               actor
) {
    origin(proxy, actor);
    if (sEnabled) EntityDataSpawnContext::applyPending(actor);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for ActorFactory::createBornActor and AddActorEntityProxy::reloadActor.
constexpr std::array kHooks{
    SignatureHook::bind<ActorFactoryBornComponentsHook>(
        "ActorFactory::createBornActor",
        "55 41 57 41 56 41 54 56 57 53 48 81 EC C0 00 00 00 48 8D AC 24 80 00 00 00 44 0F 29 45 30 0F 29 7D 20 0F 29 75 10 48 C7 45 08 FE FF FF FF 49 89 D4"_sig,
        sBornTarget
    ),
    SignatureHook::bind<SpawnReloadComponentsHook>(
        "AddActorEntityProxy::reloadActor",
        "48 89 D1 E9 ?? ?? ?? ?? CC CC CC CC CC CC CC CC 56 57 53 48 83 EC 30 4C 89 C7 48 89 D3 48 89 CE"_sig,
        sReloadTarget
    ),
};
} // namespace

ll::Expected<> registerSpawnHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterSpawnHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
