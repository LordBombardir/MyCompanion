#include "companion/component/behavior/Food/FoodBehavior.h"
#include "companion/component/behavior/Food/FoodHealingContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/HealableComponent.h>
#include <mc/entity/components_json_legacy/Interaction.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    HealableFoodInteractionHook,
    ll::memory::HookPriority::Normal,
    HealableComponent,
    &HealableComponent::getInteraction,
    Interaction,
    Actor&   actor,
    Player&  player,
    HandSlot hand
) {
    auto const food = FoodComponent::get(player.getItemInHandSlot(hand));

    auto result = origin(actor, player, hand);
    if (food && result.mCallback.get()) {
        auto const actorId = actor.getOrCreateUniqueID();
        int const  healing = FoodBehavior::getHealing(*food, actor.getTypeName());
        // Retain the native eligibility check, item consumption, effects and entity lifetime checks.
        // Only IDs/values are captured; the callback does not keep a borrowed Actor pointer alive.
        result.mCallback = [callback = std::move(result.mCallback.get()), actorId, healing]() mutable {
            FoodHealingContext const context(actorId, healing);
            std::move(callback)();
        };
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(ActorHealFoodHook, ll::memory::HookPriority::Normal, Actor, &Actor::heal, void, int amount) {
    origin(FoodHealingContext::getHealing(*this).value_or(amount));
}

} // namespace companion
