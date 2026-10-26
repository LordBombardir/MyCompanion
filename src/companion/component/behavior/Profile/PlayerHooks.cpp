#include "companion/component/behavior/Profile/ProfileRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/SerializedSkinRef.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerUpdateProfileCacheHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::updateSkin,
    void,
    SerializedSkinRef const& skin,
    int                      clientSubId
) {
    origin(skin, clientSubId);
    cachePlayerProfile(*this);
}

} // namespace companion
