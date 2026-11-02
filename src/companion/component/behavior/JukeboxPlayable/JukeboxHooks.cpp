#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/block/actor/JukeboxBlockActor.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    JukeboxPlayableCanPushInItemHook,
    ll::memory::HookPriority::Normal,
    JukeboxBlockActor,
    &JukeboxBlockActor::$canPushInItem,
    bool,
    int              slot,
    int              face,
    ItemStack const& item
) {
    auto const result = JukeboxPlayableBehavior::canInsert(item);
    return result ? *result : origin(slot, face, item);
}

} // namespace companion
