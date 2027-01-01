#include "companion/component/behavior/KineticWeapon/KineticWeaponBehavior.h"

#include "companion/Main.h"
#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponUseContext.h"
#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/types/KineticWeaponComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/GameType.h>

#include <limits>

namespace companion {

static constexpr int UseDuration = std::numeric_limits<int>::max();

static bool matches(ItemStackBase const& a, ItemStackBase const& b) {
    return !a.isNull() && !b.isNull() && a.mCount == b.mCount && a.matchesItem(b) && a.hasSameUserData(b);
}

bool KineticWeaponBehavior::hasNativeKinetic(ItemStackBase const& stack) {
    return !stack.isNull() && stack.mItem
        && stack.mItem->getComponent(HashedString{"minecraft:kinetic_weapon"}) != nullptr;
}

bool KineticWeaponBehavior::canStartFallback(ItemStack const& stack, int nativeDuration) {
    if (stack.isNull() || !stack.mItem || nativeDuration > 0 || hasNativeKinetic(stack)) return false;

    using Animation = SharedTypes::Legacy::UseAnimation;
    if (stack.mItem->getFood() || stack.mItem->mUseAnim == Animation::Eat
        || stack.mItem->mUseAnim == Animation::Drink) {
        return false;
    }

    return !stack.mItem->getComponent(HashedString{"minecraft:publisher_on_use"});
}

std::optional<int> KineticWeaponBehavior::durationOverride(ItemStack const& stack, int nativeDuration) {
    if (KineticWeaponUseContext::hand() == HandSlot::Offhand || !isKineticWeaponRuntimeEnabled()
        || !canStartFallback(stack, nativeDuration) || !KineticWeaponComponent::get(stack)) {
        return std::nullopt;
    }

    return UseDuration;
}

bool KineticWeaponBehavior::afterNativeUse(ItemStack const& before, ItemStack& stack, Player& player, HandSlot hand) {
    if (hand != HandSlot::Mainhand || !isKineticWeaponRuntimeEnabled() || !matches(before, stack)
        || !canStartFallback(stack, ConsumableBehavior::nativeDuration(stack))) {
        return false;
    }

    auto const config = KineticWeaponComponent::get(stack);
    if (!config) return false;

    // A custom consumable on this stack must not take over a blocked kinetic use.
    if (player.mRemoved || !player.isAlive() || player.getPlayerGameType() == GameType::Spectator
        || UseCooldownBehavior(stack).isBlocked(player)) {
        return true;
    }

    auto const& active = *player.mItemInUse->mItem;
    if (!active.isNull()) {
        if (matches(active, stack)) {
            KineticWeaponUseContext::markUsed(player);
        }

        return true;
    }

    auto const owner = player.getEntityContext().getWeakRef();

    ItemStack const source(stack);
    player.startUsingItem(source, UseDuration, hand);

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != &player || alive->mRemoved) {
        return true;
    }

    // The mutable start callback may cancel, replace the item or change its data.
    auto const& started = *player.mItemInUse->mItem;
    if (!matches(started, source) || !matches(stack, source) || !player.getStatusFlag(ActorFlags::Usingitem)) {
        return true;
    }

    if (startKineticWeaponFallback(player.getEntityContext(), *config)) KineticWeaponUseContext::markUsed(player);
    return true;
}

void KineticWeaponBehavior::afterClientFlagUpdate(Actor& actor) {
    if (!isKineticWeaponRuntimeEnabled() || !actor.isClientSide() || actor.mRemoved
        || !actor.getStatusFlag(ActorFlags::Usingitem)) {
        return;
    }

    auto const  owner = actor.getEntityContext().getWeakRef();
    auto const& held  = actor.getCarriedItem();

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != &actor || alive->mRemoved
        || !canStartFallback(held, ConsumableBehavior::nativeDuration(held))) {
        return;
    }

    if (auto config = KineticWeaponComponent::get(held)) {
        if (!startKineticWeaponFallback(actor.getEntityContext(), *config)) {
            Main::getInstance().getSelf().getLogger().warn("Could not start kinetic weapon fallback");
        }
    }
}

} // namespace companion
