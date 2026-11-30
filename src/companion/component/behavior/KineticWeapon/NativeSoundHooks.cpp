#include "companion/component/behavior/KineticWeapon/KineticNativeUseSoundContext.h"
#include "companion/interop/PredictivePlayerSound.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/sound/SoundEventIdentifier.h>
#include <mc/world/actor/player/Player.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

using PlaySoundEvent             = void (*)(Player&, SharedTypes::Legacy::LevelSoundEvent, Vec3 const&, int, bool);
using PlayResourceSound          = void (*)(Player&, ::SoundEventIdentifier const&, Vec3 const&, int, bool);
PlaySoundEvent   sPlaySoundEvent = nullptr;
void*            sResourceTarget = nullptr;
std::atomic_bool sEnabled{false};

} // namespace

LL_STATIC_HOOK(
    KineticNativeStartSoundHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sResourceTarget),
    void,
    Player&                       player,
    ::SoundEventIdentifier const& sound,
    Vec3 const&                   position,
    int                           data,
    bool                          global
) {
    if (!sEnabled || !KineticNativeUseSoundContext::suppresses(player, sound)) {
        origin(player, sound, position, data, global);
    }
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for Player::playPredictiveSynchronizedSound(SoundEventIdentifier, ...).
constexpr std::array kHooks{SignatureHook::bind<KineticNativeStartSoundHook>(
    "Player::playPredictiveSynchronizedSound(SoundEventIdentifier)",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 98 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 10 FE FF FF FF 44 89 CB 4C 89 C6 48 89 D7 49 89 CE 48 83 C1 08"_sig,
    sResourceTarget
)};
} // namespace

ll::Expected<> registerPredictiveSoundHook() {
    if (sEnabled) return {};
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for Player::playPredictiveSynchronizedSound(LevelSoundEvent, ...).
    sPlaySoundEvent = reinterpret_cast<PlaySoundEvent>(
        "55 48 83 EC 60 48 8D 6C 24 60 48 C7 45 F8 FE FF FF FF 89 55 D0 C6 45 F0 01 C6 44 24 20 00"_sig.resolve()
    );
    if (!sPlaySoundEvent) return ll::makeStringError("Predictive level sound entry not found");
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterPredictiveSoundHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

void playPredictiveSound(Player& player, SharedTypes::Legacy::LevelSoundEvent sound, Vec3 const& position) {
    if (sEnabled) sPlaySoundEvent(player, sound, position, -1, false);
}

void playPredictiveSound(Player& player, ::SoundEventIdentifier const& sound, Vec3 const& position) {
    if (sEnabled) reinterpret_cast<PlayResourceSound>(sResourceTarget)(player, sound, position, -1, false);
}

} // namespace companion
