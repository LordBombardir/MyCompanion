#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingAttempt.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/actor/Mob.h>

#include <array>

namespace companion {
namespace {
void* sSwingTarget    = nullptr;
void* sDurationTarget = nullptr;
} // namespace

LL_STATIC_HOOK(
    MobInteractSwingHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSwingTarget),
    bool,
    Mob&             mob,
    ActorSwingSource source,
    HandSlot         hand
) {
    return InteractSwingOperation::run(mob, source, hand, [&] { return origin(mob, source, hand); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ServerPlayerInteractSwingHook,
    ll::memory::HookPriority::Normal,
    ServerPlayer,
    &ServerPlayer::$swing,
    bool,
    ActorSwingSource source,
    HandSlot         hand
) {
    return ServerInteractSwingAttempt::run(*this, source, hand, [&] { return origin(source, hand); });
}

LL_STATIC_HOOK(
    InteractSwingDurationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDurationTarget),
    int,
    Mob const& mob,
    HandSlot   hand
) {
    auto const duration = InteractSwingOperation::durationOverride(mob, hand);
    return duration ? *duration : origin(mob, hand);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for Mob::swing and Mob::getModifiedSwingDuration(HandSlot).
constexpr std::array kHooks{
    SignatureHook::bind<MobInteractSwingHook>(
        "Mob::swing",
        "56 57 53 48 83 EC 20 44 89 C3 48 89 CE 80 B9 5D 04 00 00 01 75 ?? 8B BE 30 04 00 00 0F B6 96 5C 04 00 00"_sig,
        sSwingTarget
    ),
    SignatureHook::bind<InteractSwingDurationHook>(
        "Mob::getModifiedSwingDuration",
        "56 57 53 48 83 EC 20 89 D3 48 89 CE BA 03 00 00 00 E8 ?? ?? ?? ?? 48 85 C0 74 ?? 8B 78 20 FF C7 EB ?? 31 FF 48 89 F1 BA 1A 00 00 00"_sig,
        sDurationTarget
    ),
};
} // namespace

ll::Expected<> registerSwingHooks() { return installSignatureHooks(kHooks); }
void           unregisterSwingHooks() { (void)removeSignatureHooks(kHooks); }

int readSwingDuration(Mob const& mob, HandSlot hand) {
    auto const read = reinterpret_cast<int (*)(Mob const&, HandSlot)>(sDurationTarget);
    return read ? read(mob, hand) : 0;
}

} // namespace companion
