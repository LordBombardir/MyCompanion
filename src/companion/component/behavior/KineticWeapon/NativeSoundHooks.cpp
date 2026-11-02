#include "companion/component/behavior/KineticWeapon/KineticNativeUseSoundContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/sound/SoundEventIdentifier.h>
#include <mc/world/actor/player/Player.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    KineticNativeStartSoundHook,
    ll::memory::HookPriority::Normal,
    Player,
    static_cast<void (Player::*)(::SoundEventIdentifier const&, Vec3 const&, int, bool)>(
        &Player::playPredictiveSynchronizedSound
    ),
    void,
    ::SoundEventIdentifier const& sound,
    Vec3 const&                   position,
    int                           data,
    bool                          global
) {
    // Native use_modifiers callback 0x29B2CA0 calls this exact exported overload
    // with a reference to mStartSound after Player::startUsingItem (26.51.1).
    if (!KineticNativeUseSoundContext::suppresses(*this, sound)) origin(sound, position, data, global);
}

} // namespace companion
