#include "companion/component/behavior/Consumable/ConsumableAnimationState.h"
#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>

namespace companion {

namespace {
void* sRemainingTarget = nullptr;
void* sBlockingTarget  = nullptr;
void* sStartupTarget   = nullptr;
void* sIntervalTarget  = nullptr;
} // namespace

LL_STATIC_HOOK(
    PlayerConsumableRemainingHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sRemainingTarget),
    int,
    Player const& player
) {
    auto const remaining = ConsumablePoseContext::remainingOverride(player);
    return remaining ? *remaining : origin(player);
}

LL_STATIC_HOOK(
    PlayerConsumableBlockingHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBlockingTarget),
    bool,
    Player const& player
) {
    auto const blocking = ConsumablePoseContext::blockingOverride(player);
    return blocking ? *blocking : origin(player);
}

LL_STATIC_HOOK(
    PlayerConsumableStartupProgressHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sStartupTarget),
    float,
    Player const& player
) {
    auto const state = ConsumableAnimationState::get(player);
    return state ? state->startupProgress() : origin(player);
}

LL_STATIC_HOOK(
    PlayerConsumableIntervalProgressHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sIntervalTarget),
    float,
    Player const& player
) {
    auto const state = ConsumableAnimationState::get(player);
    return state ? state->intervalProgress() : origin(player);
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for the Player use-animation queries.
constexpr std::array kHooks{
    SignatureHook::bind<PlayerConsumableRemainingHook>(
        "Player::getItemUseDuration",
        "48 8B 51 10 8B 49 18 8B 42 50 4C 8B 42 48 44 29 C0 C1 E8 03 FF C8 25 EF 0A B9 05 4D 8D 14 C0"_sig,
        sRemainingTarget
    ),
    SignatureHook::bind<PlayerConsumableBlockingHook>(
        "Player::isBlocking",
        "41 57 41 56 56 57 53 48 83 EC 20 48 89 CE 48 8D 79 08 48 89 F9 BA 48 00 00 00 E8 ?? ?? ?? ??"_sig,
        sBlockingTarget
    ),
    SignatureHook::bind<PlayerConsumableStartupProgressHook>(
        "Player::getItemUseStartupProgress",
        "56 57 53 48 83 EC 20 48 89 CB 48 8D B1 58 07 00 00 48 89 F1 E8 ?? ?? ?? ?? 0F 57 C0"_sig,
        sStartupTarget
    ),
    SignatureHook::bind<PlayerConsumableIntervalProgressHook>(
        "Player::getItemUseIntervalProgress",
        "41 56 56 57 53 48 83 EC 28 48 89 CE 4C 8D B1 58 07 00 00 4C 89 F1 E8 ?? ?? ?? ?? 0F 57 C0"_sig,
        sIntervalTarget
    ),
};
} // namespace

ll::Expected<> registerConsumablePlayerAnimationHooks() { return installSignatureHooks(kHooks); }

void unregisterConsumablePlayerAnimationHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
