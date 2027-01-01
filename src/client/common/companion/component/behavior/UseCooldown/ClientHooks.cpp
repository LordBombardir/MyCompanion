
#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/gui/controls/renderers/HotBarCooldownRenderer.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/gamemode/GameMode.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    GameModeUseItemAsAttackCooldownHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::baseUseItemAsAttack,
    bool,
    ItemStack const& item,
    Vec3 const&      aimDirection,
    HandSlot         hand
) {
    // Build input inlines the native cooldown check. This call still receives the exact stack.
    if (UseCooldownBehavior(item).isBlocked(mPlayer)) return false;

    return origin(item, aimDirection, hand);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    HotBarCustomCooldownRenderHook,
    ll::memory::HookPriority::Normal,
    HotBarCooldownRenderer,
    &HotBarCooldownRenderer::$render,
    void,
    MinecraftUIRenderContext& renderContext,
    IClientInstance&          client,
    UIControl&                owner,
    int                       renderPass
) {
    auto* player = client.getLocalPlayer();

    int const slot = getHotBarIndex(owner);
    if (player && slot >= 0 && slot < 9) {
        // Native rendering asks Item::getCooldownCategory without an ItemStack.
        UseCooldownContext const context(player->getInventory().getItem(slot), *player);

        origin(renderContext, client, owner, renderPass);
        return;
    }

    origin(renderContext, client, owner, renderPass);
}

} // namespace companion
