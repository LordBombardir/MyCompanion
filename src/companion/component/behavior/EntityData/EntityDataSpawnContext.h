#pragma once

#include "companion/component/structs/EntityData.h"

#include <ll/api/Expected.h>
#include <mc/deps/ecs/WeakEntityRef.h>

#include <optional>
#include <vector>

class Actor;
class Item;
class ItemStackBase;

namespace companion {

ll::Expected<> registerProjectileHooks();
void           unregisterProjectileHooks();
ll::Expected<> registerDispenseHooks();
void           unregisterDispenseHooks();
ll::Expected<> registerSpawnHooks();
void           unregisterSpawnHooks();
ll::Expected<> registerArmorStandPlacementHook();
void           unregisterArmorStandPlacementHook();
ll::Expected<> registerSpawnEggHooks();
void           unregisterSpawnEggHooks();

// Owns the source description until a synchronous item operation finishes. An
// empty nested operation is a barrier: it cannot inherit another item's data.
class EntityDataSpawnContext final {
public:
    enum class ApplicationPoint { NativeReload, OperationComplete };

    EntityDataSpawnContext(
        ItemStackBase const& source,
        Actor const*         spawner,
        bool                 clientSide,
        Actor const*         interactionTarget = nullptr,
        ApplicationPoint     applicationPoint  = ApplicationPoint::NativeReload
    );
    ~EntityDataSpawnContext();

    EntityDataSpawnContext(EntityDataSpawnContext const&)            = delete;
    EntityDataSpawnContext& operator=(EntityDataSpawnContext const&) = delete;

    [[nodiscard]] static std::optional<std::string> spawnEggId(Item const& item);
    static void                                     markCreated(Actor& actor, Actor const* spawner);
    static void                                     applyPending(Actor& actor);

    void finish(Actor* created);
    void finish();

private:
    struct PendingEntity {
        WeakEntityRef mEntity;
        bool          mReady = false;
    };

    Item const*                mItem;
    Actor const*               mSpawner;
    Actor const*               mInteractionTarget;
    std::optional<EntityData>  mData;
    std::vector<PendingEntity> mPending;
    ApplicationPoint           mApplicationPoint;
    bool                       mApplying = false;
    EntityDataSpawnContext*    mPrevious;

    static thread_local EntityDataSpawnContext* mCurrent;
    void                                        apply(Actor& actor);
    bool                                        forwardToPrevious(Actor& actor, PendingEntity const& pending);
};

} // namespace companion
