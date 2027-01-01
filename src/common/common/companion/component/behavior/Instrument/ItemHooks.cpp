#include "companion/component/behavior/Instrument/InstrumentUseContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/GoatHornItem.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    GoatHornInstrumentUseHook,
    ll::memory::HookPriority::Normal,
    GoatHornItem,
    &GoatHornItem::$use,
    ItemStack&,
    ItemStack& item,
    Player&    player,
    HandSlot   hand
) {
    InstrumentUseContext const context(player, item);
    return origin(item, player, hand);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    InstrumentSynchronizedSoundHook,
    ll::memory::HookPriority::Normal,
    Actor,
    &Actor::playSynchronizedSound,
    void,
    SharedTypes::Legacy::LevelSoundEvent event,
    Vec3 const&                          position,
    int                                  data,
    bool                                 global,
    std::optional<Vec3> const&           fireAtPosition
) {
    if (!InstrumentUseContext::replaceSound(*this, event, position)) {
        origin(event, position, data, global, fireAtPosition);
    }
}

} // namespace companion
