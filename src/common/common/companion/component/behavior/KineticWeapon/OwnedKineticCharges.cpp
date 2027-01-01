#include "companion/component/behavior/KineticWeapon/OwnedKineticCharges.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/entity/components/DealKineticDamageComponent.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/provider/SynchedActorDataAccess.h>

#include <entt/core/type_info.hpp>

#include <algorithm>
#include <mutex>
#include <vector>

namespace companion {

static_assert(entt::type_hash<DealKineticDamageComponent>::value() == 0x6B006DFE);

struct OwnedKineticCharge {
    WeakEntityRef                     mOwner;
    DealKineticDamageComponent const* mComponent;
};

static std::vector<OwnedKineticCharge> sCharges;
static std::mutex                      sMutex;

static void removeCharge(OwnedKineticCharge const& charge) {
    auto owner = charge.mOwner.tryUnwrap();
    if (!owner) return;

    auto& entity = owner->getEntityContext();

    auto const current = entity.tryGetComponent<DealKineticDamageComponent>();
    if (!current || &*current != charge.mComponent) return;

    // Remove our native damage state before invoking any mutable stop callback.
    // A callback is free to begin a new native use; it must survive this cleanup.
    // Use the existing native pool's virtual removal. The templated registry
    // remove<T> instantiates a new storage<T> vtable, including unavailable
    // constructors and copies of the SDK's opaque KineticEffectConditions.
    auto* pool = entity.getRegistry().storage(entt::type_hash<DealKineticDamageComponent>::value());
    if (!pool) return;

    pool->remove(entity.mEntity);

    if (owner->mRemoved || !owner->getStatusFlag(ActorFlags::Usingitem)) return;

    if (owner->isPlayer()) static_cast<Player&>(*owner).stopUsingItem();
    else SynchedActorDataAccess::setActorFlag(entity, ActorFlags::Usingitem, false);
}

void OwnedKineticCharges::forget(EntityContext& entity) noexcept {
    try {
        std::lock_guard lock(sMutex);
        std::erase_if(sCharges, [&](OwnedKineticCharge const& charge) {
            auto owner = charge.mOwner.tryUnwrap();
            return !owner || &owner->getEntityContext() == &entity;
        });
    } catch (...) {}
}

void OwnedKineticCharges::remember(WeakEntityRef const& owner) noexcept {
    try {
        auto liveOwner = owner.tryUnwrap();
        if (!liveOwner) return;

        auto& entity = liveOwner->getEntityContext();

        auto const component = entity.tryGetComponent<DealKineticDamageComponent>();
        if (!component) return;

        std::lock_guard lock(sMutex);
        std::erase_if(sCharges, [&](OwnedKineticCharge const& charge) {
            auto live = charge.mOwner.tryUnwrap();
            return !live || &live->getEntityContext() == &entity;
        });

        sCharges.push_back({owner, &*component});
    } catch (...) {}
}

bool OwnedKineticCharges::clear() noexcept {
    std::vector<OwnedKineticCharge> pending;
    try {
        {
            std::lock_guard lock(sMutex);
            pending.swap(sCharges);
        }

        bool cleared = true;
        for (auto const& charge : pending) {
            try {
                removeCharge(charge);
            } catch (...) {
                cleared = false;

                std::lock_guard lock(sMutex);
                sCharges.push_back(charge);
            }
        }

        return cleared;
    } catch (...) {
        return false;
    }
}

bool OwnedKineticCharges::owns(Actor const& actor) noexcept {
    try {
        auto const current = actor.getEntityContext().tryGetComponent<DealKineticDamageComponent>();
        if (!current) return false;

        std::lock_guard lock(sMutex);
        return std::any_of(sCharges.begin(), sCharges.end(), [&](OwnedKineticCharge const& charge) {
            auto owner = charge.mOwner.tryUnwrap();
            return owner && &*owner == &actor && charge.mComponent == &*current;
        });
    } catch (...) {
        return false;
    }
}

} // namespace companion
