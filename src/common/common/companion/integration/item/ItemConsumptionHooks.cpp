#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Consumable/ConsumableCompletionContext.h"
#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerUseItemComponentsHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$useItem,
    void,
    ItemStackBase& item,
    ItemUseMethod  method,
    bool           consumeItem
) {
    UseCooldownBehavior const cooldown(item);
    ConsumableCompletionContext::onUseItem(*this, item, method);

    origin(item, method, consumeItem);
    if (method != ItemUseMethod::Attack && method != ItemUseMethod::Unknown) {
        cooldown.start(*this);
    }
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemUseTimeDepletedComponentsHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$useTimeDepleted,
    ItemUseMethod,
    ItemStack& item,
    Level*     level,
    Player*    player
) {
    return ConsumableBehavior::finishFallback(item, player, origin(item, level, player));
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemUseTimeDepletedComponentsHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$useTimeDepleted,
    ItemUseMethod,
    ItemStack& item,
    Level*     level,
    Player*    player
) {
    return ConsumableBehavior::finishFallback(item, player, origin(item, level, player));
}

} // namespace companion
