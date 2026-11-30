#include "companion/component/behavior/UseCooldown/ClientHooks.h"

#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/gui/controls/renderers/HotBarCooldownRenderer.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/gamemode/GameMode.h>
#include <mc/world/item/ItemStack.h>

#include <array>

namespace companion {

namespace {
void* sUseItemAsAttackTarget = nullptr;
void* sHotBarRenderTarget = nullptr;
}

LL_STATIC_HOOK(
    GameModeUseItemAsAttackCooldownHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sUseItemAsAttackTarget),
    bool,
    GameMode&        mode,
    ItemStack const& item,
    Vec3 const&      aimDirection,
    HandSlot         hand
) {
    // Build input inlines the native cooldown check. This call still receives the exact stack.
    if (UseCooldownBehavior(item).isBlocked(mode.mPlayer)) return false;

    return origin(mode, item, aimDirection, hand);
}

LL_STATIC_HOOK(
    HotBarCustomCooldownRenderHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sHotBarRenderTarget),
    void,
    HotBarCooldownRenderer&   renderer,
    MinecraftUIRenderContext& renderContext,
    IClientInstance&          client,
    UIControl&                owner,
    int                       renderPass
) {
    auto* player = client.getLocalPlayer();

    int const slot = renderer.getHotBarIndex(owner);
    if (player && slot >= 0 && slot < 9) {
        // Native rendering asks Item::getCooldownCategory without an ItemStack.
        UseCooldownContext const context(player->getInventory().getItem(slot), *player);

        origin(renderer, renderContext, client, owner, renderPass);
        return;
    }

    origin(renderer, renderContext, client, owner, renderPass);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for GameMode::baseUseItemAsAttack and HotBarCooldownRenderer::render.
constexpr std::array kHooks{
    SignatureHook::bind<GameModeUseItemAsAttackCooldownHook>(
        "GameMode::baseUseItemAsAttack",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 58 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 D0 00 00 00 FE FF FF FF 44 89 CB 4D 89 C6"_sig,
        sUseItemAsAttackTarget
    ),
    SignatureHook::bind<HotBarCustomCooldownRenderHook>(
        "HotBarCooldownRenderer::render",
        "41 57 41 56 56 57 53 48 83 EC 50 4C 89 CE 48 89 CF 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 48"_sig,
        sHotBarRenderTarget
    ),
};
} // namespace

ll::Expected<> registerClientUseCooldownHooks() { return installSignatureHooks(kHooks); }

void unregisterClientUseCooldownHooks() {
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
