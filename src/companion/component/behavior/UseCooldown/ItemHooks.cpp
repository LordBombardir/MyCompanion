#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ItemUseMethod.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseStartCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::startCooldown,
    void,
    Player&                       player,
    SharedTypes::ItemCooldownType type
) {
    UseCooldownBehavior const cooldown(*this);
    if (type == SharedTypes::ItemCooldownType::Use && cooldown.hasCooldown()) {
        cooldown.start(player);
        return;
    }

    origin(player, type);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerStartCustomCooldownHook,
    ll::memory::HookPriority::Normal,
    Player,
    static_cast<void (Player::*)(HashedString const&, int, bool)>(&Player::startItemCooldown),
    void,
    HashedString const& category,
    int                 tickDuration,
    bool                updateClient
) {
    // Native item overrides can write their own duration after the consumption event.
    if (auto* context = UseCooldownContext::find(nullptr, this); context && context->matchesCategory(category)) {
        if (context->claimStart()) {
            auto const& cooldown = context->getCooldown();
            origin(cooldown.getCategory(), cooldown.getDurationTicks(), updateClient);
        }

        return;
    }

    origin(category, tickDuration, updateClient);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerUseItemCooldownHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$useItem,
    void,
    ItemStackBase& item,
    ItemUseMethod  method,
    bool           consumeItem
) {
    // Snapshot before the last item (and its component NBT) can be consumed.
    UseCooldownBehavior const cooldown(item);
    origin(item, method, consumeItem);

    if (method != ItemUseMethod::Attack && method != ItemUseMethod::Unknown) {
        cooldown.start(*this);
    }
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerCompleteUsingItemCooldownHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::completeUsingItem,
    void
) {
    // Food/potion completion runs on a later tick, outside GameMode::useItem.
    UseCooldownContext const context(mItemInUse->mItem.get(), *this);
    origin();
}

} // namespace companion
