#include "companion/component/behavior/Lock/LockBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/level/block/Block.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    LockedContainerUseHook,
    ll::memory::HookPriority::Normal,
    Block,
    &Block::use,
    bool,
    Player&             player,
    BlockPos const&     position,
    uchar               face,
    HandSlot            hand,
    std::optional<Vec3> hit
) {
    if (LockBehavior::blocksInteraction(player, position)) return true;
    return origin(player, position, face, hand, hit);
}

} // namespace companion
