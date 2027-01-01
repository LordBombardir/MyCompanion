#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"

#include "companion/Main.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableBehavior.h"
#include "companion/patch/JukeboxPlayable/JukeboxReadPatch.h"
#include "companion/runtime/SignatureHooks.h"
#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/item/MusicDiscPlayback.h>
#include <mc/world/item/MusicDiscPlaybackInfo.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};
static void*            sPlaybackTarget = nullptr;
using JukeboxPlaybackResult             = std::optional<MusicDiscPlaybackInfo>;

// JukeboxBlockActor::canPushInItem forwards to MusicDiscPlayback::canInsert.
LL_AUTO_STATIC_HOOK(
    JukeboxCanInsertHook,
    ll::memory::HookPriority::Normal,
    &MusicDiscPlayback::canInsert,
    bool,
    ItemStackBase const& stack
) {
    if (auto const record = JukeboxPlayableBehavior::playbackStack(stack)) return origin(*record);
    return origin(stack);
}

// The native helper serves both MusicDiscPlayback::resolve and the direct
// player-interaction path. R8 is the optional resource context, borrowed as-is.
LL_STATIC_HOOK(
    JukeboxPlaybackHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPlaybackTarget),
    JukeboxPlaybackResult*,
    JukeboxPlaybackResult* result,
    ItemStackBase const&   stack,
    void const*            resourceContext
) {
    if (auto const record = JukeboxPlayableBehavior::playbackStack(stack)) {
        return origin(result, *record, resourceContext);
    }
    return origin(result, stack, resourceContext);
}

using ll::memory_literals::operator""_sig;

// TODO: Request MCAPI for the 3-argument shared playback resolver used by JukeboxBlock::use.
static constexpr std::array Hooks{
    SignatureHook::bind<JukeboxPlaybackHook>(
        "music-disc playback resolver",
#ifdef LL_PLAT_C
        "55 41 57 41 56 41 54 56 57 53 48 81 EC C0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 38 FE FF FF FF 48 89 CE 48 8B 42 08 48 85 C0 0F 84 ?? ?? ?? ??"_sig,
#else
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC B8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 30 FE FF FF FF 48 89 CE 48 8B 42 08"_sig,
#endif
        sPlaybackTarget
    ),
};

ll::Expected<> enableJukeboxPlayableRuntime() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(Hooks); !result) return result;
    if (auto result = applyJukeboxReadPatch(); !result) {
        if (!removeSignatureHooks(Hooks)) {
            Main::getInstance().getSelf().getLogger().warn("Could not roll back jukebox playable hooks");
        }
        return result;
    }

    sEnabled = true;
    return {};
}

void disableJukeboxPlayableRuntime() {
    sEnabled = false;
    restoreJukeboxReadPatch();
    if (!removeSignatureHooks(Hooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove jukebox playable hooks");
    }
}

bool isJukeboxPlayableRuntimeEnabled() { return sEnabled; }

} // namespace companion
