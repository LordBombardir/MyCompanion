
#include "companion/component/behavior/Lock/LockPlacementContext.h"
#include "companion/component/behavior/Profile/ProfilePlacementContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/BlockSource.h>

namespace companion {

// SkullItem inlines its placement-position calculation. This native callback
// receives the final position and runs before the source item is consumed.
LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemPlaceComponentsBlockDataHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::updateCustomBlockEntityTag,
    void,
    BlockSource&    source,
    ItemStackBase&  item,
    BlockPos const& position
) {
    ProfilePlacementContext const profile(item);
    LockPlacementContext const    locked(item);

    origin(source, item, position);

    profile.finish(source, position);
    locked.finish(source, position);
}

} // namespace companion
