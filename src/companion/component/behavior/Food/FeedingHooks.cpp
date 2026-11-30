#include "companion/component/behavior/Food/FoodBehavior.h"
#include "companion/component/behavior/Food/FoodHealingContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/HealableComponent.h>
#include <mc/entity/components_json_legacy/Interaction.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sInteractionTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    HealableFoodInteractionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sInteractionTarget),
    Interaction*,
    HealableComponent& component,
    Interaction*       storage,
    Actor&             actor,
    Player&            player,
    HandSlot           hand
) {
    if (!sEnabled) return origin(component, storage, actor, player, hand);
    auto const food = FoodComponent::get(player.getItemInHandSlot(hand));

    auto* result = origin(component, storage, actor, player, hand);
    if (food && result->mCallback.get()) {
        auto const actorId = actor.getOrCreateUniqueID();
        int const  healing = FoodBehavior::getHealing(*food, actor.getTypeName());
        // Retain the native eligibility check, item consumption, effects and entity lifetime checks.
        // Only IDs/values are captured; the callback does not keep a borrowed Actor pointer alive.
        result->mCallback = [callback = std::move(result->mCallback.get()), actorId, healing]() mutable {
            FoodHealingContext const context(actorId, healing);
            std::move(callback)();
        };
    }

    return result;
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for HealableComponent::getInteraction with HandSlot.
constexpr std::array kHooks{SignatureHook::bind<HealableFoodInteractionHook>(
    "HealableComponent::getInteraction",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 4C 89 CF 4C 89 C3 48 89 D6 49 89 CD 44 0F B6 B5 00 01 00 00"_sig,
    sInteractionTarget
)};
} // namespace

ll::Expected<> registerFeedingHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterFeedingHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

LL_AUTO_TYPE_INSTANCE_HOOK(ActorHealFoodHook, ll::memory::HookPriority::Normal, Actor, &Actor::heal, void, int amount) {
    origin(FoodHealingContext::getHealing(*this).value_or(amount));
}

} // namespace companion
