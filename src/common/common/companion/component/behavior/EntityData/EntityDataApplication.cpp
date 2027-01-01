#include "companion/component/behavior/EntityData/EntityDataBehavior.h"

#include <mc/dataloadhelper/DefaultDataLoadHelper.h>
#include <mc/world/actor/Actor.h>

namespace companion {

bool EntityDataBehavior::apply(Actor& actor, EntityData const& data) {
    if (actor.isClientSide() || actor.isPlayer() || !data.matches(actor.getTypeName())) return false;

    CompoundTag saved;
    if (!actor.save(saved)) return false;

    auto merged = merge(actor.getTypeName(), saved, data);
    if (!merged) return false;

    DefaultDataLoadHelper helper;
    if (actor.load(*merged, helper)) return true;

    // Native loading may have changed some fields before rejecting the data.
    actor.load(saved, helper);
    return false;
}

} // namespace companion
