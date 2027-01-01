#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerFeedConsumableHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$feed,
    void,
    int itemId
) {
    // Feed reconstructs a stack from itemId alone, losing consumable's NBT.
    // Its combined native sound/particles are replaced by server presentation.
    if (!sEnabled || !ConsumablePresentationBehavior::replacesNativeFeed(*this)) origin(itemId);
}

ll::Expected<> registerConsumableFeedHook() {
    sEnabled = true;
    return {};
}

void unregisterConsumableFeedHook() { sEnabled = false; }

} // namespace companion
