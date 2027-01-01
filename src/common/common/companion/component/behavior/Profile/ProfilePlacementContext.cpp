#include "companion/component/behavior/Profile/ProfilePlacementContext.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"

#include <mc/world/level/BlockSource.h>
#include <mc/world/level/block/actor/SkullBlockActor.h>

namespace companion {

ProfilePlacementContext::ProfilePlacementContext(ItemStackBase const& item)
: mPlayerHead(ProfileBehavior::isPlayerHead(item)) {
    if (mPlayerHead) {
        if (auto const* value = ComponentStorage::get(item, "profile")) mProfile = *value;
    }
}

void ProfilePlacementContext::finish(BlockSource& source, BlockPos const& position) const {
    if (!mPlayerHead) return;

    auto* actor = source.getBlockEntity(position);
    if (!actor || actor->getType() != BlockActorType::Skull) return;

    ProfileBlockData::set(*actor, mProfile);
    static_cast<SkullBlockActor*>(actor)->setChanged();
    static_cast<SkullBlockActor*>(actor)->onChanged(source);
}

} // namespace companion
