#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sFeedTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    PlayerFeedConsumableHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sFeedTarget),
    void,
    Player& player,
    int     itemId
) {
    // Feed reconstructs a stack from itemId alone, losing consumable's NBT.
    // Its combined native sound/particles are replaced by server presentation.
    if (!sEnabled || !ConsumablePresentationBehavior::replacesNativeFeed(player)) origin(player, itemId);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for Player::feed(int).
constexpr std::array kHooks{SignatureHook::bind<PlayerFeedConsumableHook>(
    "Player::feed",
    "56 57 48 83 EC 78 89 D7 48 89 CE 48 8B 89 00 02 00 00 48 8B 01 48 8B 80 E8 09 00 00 FF 15 ?? ?? ?? ??"_sig,
    sFeedTarget
)};
} // namespace

ll::Expected<> registerConsumableFeedHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterConsumableFeedHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
