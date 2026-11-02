#pragma once

#include "companion/component/types/ConsumableComponent.h"
#include "companion/component/types/FoodComponent.h"

#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ItemUseMethod.h>

class Player;
class ItemStack;

namespace companion {

// Owns the source NBT through native last-item consumption and conversion to a remainder.
// Completion effects run after native food/potion handlers, once per accepted consumption.
class ConsumableCompletionContext final {
public:
    ConsumableCompletionContext(Player& player, ItemStack const& item);
    ~ConsumableCompletionContext();

    ConsumableCompletionContext(ConsumableCompletionContext const&)            = delete;
    ConsumableCompletionContext& operator=(ConsumableCompletionContext const&) = delete;

    [[nodiscard]] bool isReady() const;
    void               finish();

    static void               onUseItem(Player const& player, ItemStackBase const& item, ItemUseMethod method);
    [[nodiscard]] static bool consumeFallback(Player& player, ItemStack& item);

private:
    [[nodiscard]] bool matches(Player const& player, ItemStackBase const& item) const;

    Player&                      mPlayer;
    ItemStackBase                mSource;
    std::optional<Consumable>    mConsumable;
    std::optional<Food>          mFood;
    bool                         mAllowFallback;
    bool                         mManagesTimer;
    bool                         mReady     = false;
    bool                         mFinished  = false;
    bool                         mConsuming = false;
    ItemUseMethod                mMethod    = ItemUseMethod::Unknown;
    ConsumableCompletionContext* mPrevious;

    static thread_local ConsumableCompletionContext* mCurrent;
};

} // namespace companion
