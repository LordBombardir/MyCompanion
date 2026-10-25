#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/gui/controls/renderers/HotBarCooldownRenderer.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsOnCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isOnCooldown,
    bool,
    Player&                       player,
    SharedTypes::ItemCooldownType type
) {
    UseCooldownBehavior const cooldown(*this);
    if (type == SharedTypes::ItemCooldownType::Use && cooldown.hasCooldown()) {
        return cooldown.isBlocked(player);
    }

    return origin(player, type);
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
