#include "companion/component/behavior/KineticWeapon/KineticNativeUseSoundContext.h"
#include "companion/interop/PredictivePlayerSound.h"

#include <ll/api/memory/Hook.h>
#include <mc/sound/SoundEventIdentifier.h>
#include <mc/world/actor/player/Player.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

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
    if (!sEnabled || !KineticNativeUseSoundContext::suppresses(*this, sound)) {
        origin(sound, position, data, global);
    }
}

ll::Expected<> registerPredictiveSoundHook() {
    sEnabled = true;
    return {};
}

void unregisterPredictiveSoundHook() { sEnabled = false; }

void playPredictiveSound(Player& player, SharedTypes::Legacy::LevelSoundEvent sound, Vec3 const& position) {
    if (sEnabled) player.playPredictiveSynchronizedSound(sound, position, -1, false);
}

void playPredictiveSound(Player& player, ::SoundEventIdentifier const& sound, Vec3 const& position) {
    if (sEnabled) player.playPredictiveSynchronizedSound(sound, position, -1, false);
}

} // namespace companion
