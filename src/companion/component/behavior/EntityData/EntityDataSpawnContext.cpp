#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"

#include "companion/component/behavior/EntityData/EntityDataBehavior.h"
#include "companion/component/types/EntityDataComponent.h"

#include <mc/world/actor/Actor.h>
#include <mc/world/item/ItemStackBase.h>

#include <algorithm>

namespace companion {

thread_local EntityDataSpawnContext* EntityDataSpawnContext::mCurrent = nullptr;

EntityDataSpawnContext::EntityDataSpawnContext(
    ItemStackBase const& source,
    Actor const*         spawner,
    bool                 clientSide,
    Actor const*         interactionTarget,
    ApplicationPoint     applicationPoint
)
: mItem(source.mItem.get()),
  mSpawner(spawner),
  mInteractionTarget(interactionTarget),
  mData(clientSide ? std::nullopt : EntityDataComponent::get(source)),
  mApplicationPoint(applicationPoint),
  mPrevious(mCurrent) {
    mCurrent = this;
}

EntityDataSpawnContext::~EntityDataSpawnContext() { mCurrent = mPrevious; }

std::optional<std::string> EntityDataSpawnContext::spawnEggId(Item const& item) {
    auto const* context = mCurrent;
    if (!context || context->mApplying || context->mItem != &item || !context->mData) return std::nullopt;

    return context->mData->mId;
}

void EntityDataSpawnContext::markCreated(Actor& actor, Actor const* spawner) {
    auto* context = mCurrent;
    if (!context || context->mApplying || !context->mData
        || (context->mSpawner != spawner && (!context->mInteractionTarget || context->mInteractionTarget != spawner))
        || actor.isPlayer() || !context->mData->matches(actor.getTypeName())) {
        return;
    }

    // mData exists only in an authoritative server operation. A factory actor
    // has no level yet: Actor::isClientSide() would misclassify it as a client.
    // EntityDataBehavior::apply checks the side after native publication.
    auto const alreadyPending = std::any_of(context->mPending.begin(), context->mPending.end(), [&](auto const& ref) {
        auto pending = ref.mEntity.tryUnwrap();
        return pending && &*pending == &actor;
    });

    if (!alreadyPending) context->mPending.push_back({actor.getEntityContext().getWeakRef()});
}

void EntityDataSpawnContext::applyPending(Actor& actor) {
    auto* context = mCurrent;
    if (!context || context->mApplying || !context->mData) return;

    auto pending = std::find_if(context->mPending.begin(), context->mPending.end(), [&](auto const& ref) {
        auto value = ref.mEntity.tryUnwrap();
        return value && &*value == &actor;
    });

    if (pending == context->mPending.end()) return;
    if (context->mApplicationPoint == ApplicationPoint::OperationComplete) {
        pending->mReady = true;
        return;
    }

    context->mPending.erase(pending);
    context->apply(actor);
}

void EntityDataSpawnContext::finish(Actor* created) {
    if (!created || mCurrent != this || mApplying || !mData) return;

    auto pending = std::find_if(mPending.begin(), mPending.end(), [&](auto const& ref) {
        auto value = ref.mEntity.tryUnwrap();
        return ref.mReady && value && &*value == created;
    });

    if (pending == mPending.end()) return;

    auto const entry = *pending;
    mPending.erase(pending);

    if (!forwardToPrevious(*created, entry)) apply(*created);
}

void EntityDataSpawnContext::finish() {
    if (mCurrent != this || mApplying || !mData) return;

    std::vector<PendingEntity> pending;
    pending.swap(mPending);

    for (auto const& entry : pending) {
        if (!entry.mReady) continue;
        if (auto actor = entry.mEntity.tryUnwrap()) {
            if (!forwardToPrevious(*actor, entry)) apply(*actor);
        }
    }
}

bool EntityDataSpawnContext::forwardToPrevious(Actor& actor, PendingEntity const& pending) {
    // Delegating dispense/projectile hooks describe one item operation. Let its
    // outer scope finish native setup before loading data, exactly once.
    auto* parent = mPrevious;
    if (!parent || parent->mApplying || parent->mApplicationPoint != ApplicationPoint::OperationComplete
        || parent->mItem != mItem || !parent->mData || parent->mData->mId != mData->mId
        || !parent->mData->mData.equals(mData->mData)) {
        return false;
    }

    auto found = std::find_if(parent->mPending.begin(), parent->mPending.end(), [&](auto const& entry) {
        auto value = entry.mEntity.tryUnwrap();
        return value && &*value == &actor;
    });

    if (found == parent->mPending.end()) parent->mPending.push_back(pending);
    else found->mReady = found->mReady || pending.mReady;

    return true;
}

void EntityDataSpawnContext::apply(Actor& actor) {
    struct ApplyingGuard {
        bool& mFlag;
        explicit ApplyingGuard(bool& flag) : mFlag(flag) { mFlag = true; }
        ~ApplyingGuard() { mFlag = false; }
    } guard(mApplying);

    EntityDataBehavior::apply(actor, *mData);
}

} // namespace companion
