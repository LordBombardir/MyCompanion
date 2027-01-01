#include "companion/component/behavior/DeathProtection/DeathProtectionVisual.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/world/actor/ActorEvent.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    DeathProtectionScreenAnimationHook,
    ll::memory::HookPriority::Normal,
    LocalPlayer,
    &LocalPlayer::$handleEntityEvent,
    void,
    ActorEvent event,
    int        data
) {
    origin(event, data);
    if (event != ActorEvent::TalismanActivate || data == 0) return;

    auto const visual = DeathProtectionVisual::decode(data);
    if (visual.mItemId == 0) return;

    using namespace ll::memory_literals;
    using Init = void (*)(ItemStackBase&, int, int, int, bool);

    // TODO: Request MCAPI for ItemStackBase::init(int, int, int, bool).
    static auto const init = reinterpret_cast<Init>(
        "56 57 48 83 EC 58 44 89 C0 48 89 CE 48 8B 0D ?? ?? ?? ?? 48 31 E1 48 89 4C 24 50 31 C9"_sig.resolve()
    );
    if (!init) return;

    ItemStack item;
    init(item, visual.mItemId, 1, visual.mAux, false);

    if (item.isNull()) return;
    // Native handling owns the particles, easing and 40-tick animation timer.
    // Its getEquippedTotem() lookup only recognizes an actual vanilla totem.
    mItemActivationItem = item;
}

} // namespace companion
