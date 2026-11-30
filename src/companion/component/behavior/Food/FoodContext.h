#pragma once

#include "companion/component/types/FoodComponent.h"

#include <mc/world/item/components/IFoodItemComponent.h>

namespace companion {

// A native food view borrowed only for the lifetime of the current stack operation.
// Each nested operation owns a separate adapter; native Item data is never modified.
class FoodContext final {
public:
    explicit FoodContext(ItemStackBase const& stack, Player const* eatingPlayer = nullptr);
    ~FoodContext();

    FoodContext(FoodContext const&)            = delete;
    FoodContext& operator=(FoodContext const&) = delete;

    [[nodiscard]] static IFoodItemComponent* adapt(Item const& item, IFoodItemComponent* native);
    [[nodiscard]] static std::optional<Food> getEatingFood(Player const& player);

private:
    class NativeFood final : public IFoodItemComponent {
    public:
        Food                mFood;
        IFoodItemComponent* mOriginal{};

        [[nodiscard]] int   getNutrition() const override;
        [[nodiscard]] float getSaturationModifier() const override;
        [[nodiscard]] bool  canAlwaysEat() const override;
        Item const*         eatItem(ItemStack& instance, Actor& actor, Level& level) override;
        void                use(ItemOnUseResult& result, ItemStack& instance, Player& player, HandSlot hand) override;
        Item const*         useTimeDepleted(
            ItemUseMethod&   method,
            ItemStack const& initial,
            ItemStack&       instance,
            Player&          player,
            Level&           level
        ) override;
    };

    Item const*         mItem;
    Player const*       mEatingPlayer;
    std::optional<Food> mFood;
    NativeFood          mAdapter;
    FoodContext*        mPrevious;

    static thread_local FoodContext* mCurrent;
};

} // namespace companion
