#include "companion/component/behavior/Consumable/ConsumableCompletionContext.h"
#include "companion/component/behavior/Consumable/ConsumableUseContext.h"
#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/component/behavior/Food/FoodContext.h"
#include "companion/component/behavior/KineticWeapon/KineticReleaseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponUseContext.h"
#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/gamemode/GameMode.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemUsedOnEventContext.h>

#include <optional>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    GameModeUseItemContextHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::$useItem,
    bool,
    ItemStack& item,
    HandSlot   handSlot
) {
    EntityDataSpawnContext entityData(
        item,
        &mPlayer,
        mPlayer.isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );

    ConsumableUseContext const    consumption(mPlayer);
    KineticWeaponUseContext const kinetic(mPlayer, handSlot);
    FoodContext const             food(item);
    UseCooldownContext const      context(item, mPlayer);

    auto const& cooldown = context.getCooldown();
    if (cooldown.isBlocked(mPlayer)) return false;

    bool const result = origin(item, handSlot) || consumption.wasUsed() || kinetic.wasUsed();
    entityData.finish();

    // Immediate actions start their cooldown here. An active use waits for completion.
    if (result && mPlayer.mItemInUse->mItem->isNull()) cooldown.start(mPlayer);
    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackUseOnContextHook,
    ll::memory::HookPriority::Normal,
    ItemStack,
    &ItemStack::useOn,
    InteractionResult,
    Actor&                 actor,
    BlockPos const&        position,
    uchar                  face,
    HandSlot               handSlot,
    Vec3 const&            hit,
    ItemUsedOnEventContext eventContext
) {
    EntityDataSpawnContext entityData(
        *this,
        &actor,
        actor.isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    FoodContext const food(*this);

    // Block interaction (opening containers, pressing buttons) happens before
    // this item-use boundary and must remain available during item cooldown.
    if (!actor.isPlayer()) {
        auto const result = origin(actor, position, face, handSlot, hit, eventContext);

        entityData.finish();
        return result;
    }

    auto& player = static_cast<Player&>(actor);

    UseCooldownContext const context(*this, player);

    auto const& cooldown = context.getCooldown();
    if (cooldown.isBlocked(player)) return {};

    auto const result = origin(actor, position, face, handSlot, hit, eventContext);
    entityData.finish();

    if (result.mSuccess) cooldown.start(player);

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerCompleteUsingItemContextHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::completeUsingItem,
    void
) {
    // Timed completion normally runs outside GameMode::useItem.
    ConsumableCompletionContext completion(*this, *mItemInUse->mItem);
    if (!completion.isReady()) return;

    EntityDataSpawnContext entityData(
        mItemInUse->mItem.get(),
        this,
        isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    FoodContext const food(*mItemInUse->mItem);

    // Instant consumption can complete inside GameMode::useItem. Reuse its cooldown
    // scope so native completion and the outer operation cannot start it twice.
    std::optional<UseCooldownContext> cooldown;
    if (!UseCooldownContext::find(mItemInUse->mItem->mItem.get(), this)) {
        cooldown.emplace(mItemInUse->mItem.get(), *this);
    }

    origin();
    entityData.finish();
    completion.finish();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerReleaseUsingItemContextHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::releaseUsingItem,
    void
) {
    KineticReleaseContext  kinetic(*this);
    EntityDataSpawnContext entityData(
        mItemInUse->mItem.get(),
        this,
        isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );

    origin();
    entityData.finish();
    kinetic.finish();
}

} // namespace companion
