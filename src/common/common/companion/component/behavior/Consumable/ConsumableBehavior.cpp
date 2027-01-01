#include "companion/component/behavior/Consumable/ConsumableBehavior.h"

#include "companion/component/behavior/Consumable/ConsumableCompletionContext.h"
#include "companion/component/behavior/Consumable/ConsumableUseContext.h"
#include "companion/component/behavior/Food/FoodBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/types/KineticWeaponComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/components/IFoodItemComponent.h>
#include <mc/world/item/query/ItemOnUseResult.h>
#include <mc/world/level/GameType.h>

namespace companion {

class ConsumableNativeDurationGuard final {
public:
    explicit ConsumableNativeDurationGuard(ItemStack const& item) : mItem(item), mPrevious(mCurrent) {
        mCurrent = this;
    }
    ~ConsumableNativeDurationGuard() { mCurrent = mPrevious; }

    ConsumableNativeDurationGuard(ConsumableNativeDurationGuard const&)            = delete;
    ConsumableNativeDurationGuard& operator=(ConsumableNativeDurationGuard const&) = delete;

    [[nodiscard]] static bool contains(ItemStack const& item) {
        for (auto* guard = mCurrent; guard; guard = guard->mPrevious) {
            if (&guard->mItem == &item) return true;
        }

        return false;
    }

private:
    ItemStack const&                                   mItem;
    ConsumableNativeDurationGuard*                     mPrevious;
    static thread_local ConsumableNativeDurationGuard* mCurrent;
};

thread_local ConsumableNativeDurationGuard* ConsumableNativeDurationGuard::mCurrent = nullptr;

static bool isNativeConsumable(ItemStackBase const& item) {
    if (item.isNull() || !item.mItem) return false;

    using Animation      = SharedTypes::Legacy::UseAnimation;
    auto const animation = item.mItem->mUseAnim;

    return item.mItem->getFood() || animation == Animation::Eat || animation == Animation::Drink;
}

int ConsumableBehavior::nativeDuration(ItemStack const& item) {
    if (item.isNull() || !item.mItem) return 0;

    ConsumableNativeDurationGuard const native(item);
    return item.mItem->getMaxUseDuration(&item);
}

bool ConsumableBehavior::isReadingNativeDuration(ItemStack const& item) {
    return ConsumableNativeDurationGuard::contains(item);
}

bool ConsumableBehavior::canStartFallback(ItemStackBase const& item) {
    if (item.isNull() || !item.mItem || isNativeConsumable(item)) return false;
    // Data-driven use callbacks retain their own interactions, including charging weapons.
    // Food callbacks have their own typed integration and do not need this fallback.
    if (item.mItem->getComponent(HashedString{"minecraft:publisher_on_use"})) return false;
    if (isKineticWeaponRuntimeEnabled() && KineticWeaponComponent::get(item)) return false;
    return true;
}

std::optional<int> ConsumableBehavior::durationOverride(ItemStack const& item, int nativeTicks) {
    if (ConsumableNativeDurationGuard::contains(item)) return std::nullopt;
    if (nativeTicks > 0 && !isNativeConsumable(item)) return std::nullopt;
    if (!isNativeConsumable(item) && !canStartFallback(item)) return std::nullopt;

    auto const config = ConsumableComponent::get(item);
    return config ? std::optional<int>{config->durationTicks()} : std::nullopt;
}

ConsumeUseResult ConsumableBehavior::tryUse(ItemStack& item, Player& player, HandSlot hand, bool nativeFood) {
    auto const config = ConsumableComponent::get(item);

    if (!config) return ConsumeUseResult::Unhandled;
    if (!nativeFood && (!canStartFallback(item) || nativeDuration(item) > 0)) return ConsumeUseResult::Unhandled;
    if (item.isNull() || !player.isAlive() || player.getPlayerGameType() == GameType::Spectator
        || UseCooldownBehavior(item).isBlocked(player)) {
        return ConsumeUseResult::Blocked;
    }

    auto food = FoodComponent::get(item);
    if (!food) {
        if (auto const* native = item.mItem->getFood()) {
            food = Food{native->getNutrition(), 0.0f, native->canAlwaysEat()};
        }
    }

    if (food && !FoodBehavior::canEat(player, *food)) return ConsumeUseResult::Blocked;

    auto const& active = *player.mItemInUse->mItem;
    if (!active.isNull()) {
        if (!active.matchesItem(item) || !active.hasSameUserData(item)) {
            return ConsumeUseResult::Blocked;
        }

        ConsumableUseContext::markUsed(player);
        return ConsumeUseResult::Used;
    }

    if (config->durationTicks() == 0) {
        bool consumed = false;
        {
            ConsumableUseContext const completion(player);
            player.startUsingItem(item, 0, hand);

            auto const& started = *player.mItemInUse->mItem;
            if (!started.isNull() && started.matchesItem(item) && started.hasSameUserData(item)) {
                // Native client completion sends the event and stops using; inventory
                // consumption is authoritative on the server, including zero duration.
                consumed = player.isClientSide();
                // Keep native completion events, inventory transactions and remainders,
                // including when the duration does not need a later tick.
                player.completeUsingItem();
            }

            consumed = completion.wasUsed() || consumed;
        }

        if (!consumed) {
            return ConsumeUseResult::Blocked;
        }
    } else {
        player.startUsingItem(item, config->durationTicks(), hand);
        if (player.mItemInUse->mItem->isNull()) return ConsumeUseResult::Blocked;
    }

    ConsumableUseContext::markUsed(player);
    return ConsumeUseResult::Used;
}

ItemUseMethod ConsumableBehavior::finishFallback(ItemStack& item, Player* player, ItemUseMethod nativeMethod) {
    if (nativeMethod == ItemUseMethod::Unknown && player
        && ConsumableCompletionContext::consumeFallback(*player, item)) {
        return ItemUseMethod::Consume;
    }

    return nativeMethod;
}

void ConsumableBehavior::afterNativeUse(ItemStack const& before, ItemStack& item, Player& player, HandSlot hand) {
    if (before.mCount == item.mCount && before.matchesItem(item) && before.hasSameUserData(item)) {
        if (tryUse(item, player, hand) == ConsumeUseResult::Used) return;
    }
}

bool ConsumableBehavior::tryFoodUse(ItemOnUseResult& result, ItemStack& item, Player& player, HandSlot hand) {
    auto const action = tryUse(item, player, hand, true);

    if (action == ConsumeUseResult::Unhandled) return false;
    if (action == ConsumeUseResult::Used) {
        result.mWasUsed           = true;
        result.mStartUsingHandled = true;
    }

    return true;
}

} // namespace companion
