#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"

#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableBehavior.h"
#include "companion/patch/JukeboxPlayable/JukeboxReadPatch.h"
#include "companion/runtime/SignatureHooks.h"
#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/item/MusicDiscPlaybackInfo.h>

#include <atomic>

namespace companion {

namespace {
std::atomic_bool sEnabled{false};
void*            sPlaybackTarget  = nullptr;
void*            sCanInsertTarget = nullptr;
using PlaybackResult              = std::optional<MusicDiscPlaybackInfo>;
}

LL_STATIC_HOOK(
    JukeboxCanInsertHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCanInsertTarget),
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
    PlaybackResult*,
    PlaybackResult*      result,
    ItemStackBase const& stack,
    void const*          resourceContext
) {
    if (auto const record = JukeboxPlayableBehavior::playbackStack(stack)) {
        return origin(result, *record, resourceContext);
    }
    return origin(result, stack, resourceContext);
}

namespace {
using namespace ll::memory_literals;

// JukeboxBlockActor::canPushInItem forwards to MusicDiscPlayback::canInsert.
// TODO: Request MCAPI for MusicDiscPlayback::canInsert and the shared playback resolver used by JukeboxBlock::use.
constexpr std::array kHooks{
    SignatureHook::bind<JukeboxCanInsertHook>(
        "MusicDiscPlayback::canInsert",
        "55 56 48 83 EC 28 48 8D 6C 24 20 48 C7 45 00 FE FF FF FF 48 8B 41 08 48 85 C0 74 ?? 48 8B 10 48 85 D2 74 ?? 48 89 CE"_sig,
        sCanInsertTarget
    ),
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
} // namespace

ll::Expected<> enableJukeboxPlayableRuntime() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    if (auto result = applyJukeboxReadPatch(); !result) {
        (void)removeSignatureHooks(kHooks);
        return result;
    }

    sEnabled = true;
    return {};
}

void disableJukeboxPlayableRuntime() {
    sEnabled = false;
    restoreJukeboxReadPatch();
    (void)removeSignatureHooks(kHooks);
}

bool isJukeboxPlayableRuntimeEnabled() { return sEnabled; }

} // namespace companion
