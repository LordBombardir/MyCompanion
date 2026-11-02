#include "companion/component/behavior/Food/FoodBehavior.h"

#include <mc/deps/shared_types/legacy/Difficulty.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/attribute/AttributeBuff.h>
#include <mc/world/attribute/AttributeInstance.h>
#include <mc/world/attribute/AttributeInstanceConstRef.h>
#include <mc/world/attribute/MutableAttributeWithContext.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/query/ItemOnUseResult.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/Level.h>

#include <algorithm>
#include <cstdint>
#include <limits>

namespace companion {

namespace {

class SaturationBuff final : public AttributeBuff {
public:
    explicit SaturationBuff(float amount) : AttributeBuff(amount, 2, AttributeBuffType::Unknown) {}
    [[nodiscard]] bool isInstantaneous() const override { return true; }
    [[nodiscard]] bool isSerializable() const override { return false; }
};

} // namespace

bool FoodBehavior::canEat(Player const& player, Food const& food) {
    if (!player.isAlive() || player.getPlayerGameType() == GameType::Spectator) return false;
    if (food.mCanAlwaysEat || player.getPlayerGameType() == GameType::Creative
        || player.getLevel().getDifficulty() == SharedTypes::Legacy::Difficulty::Peaceful) {
        return true;
    }

    auto const  hunger = player.getAttribute(Player::HUNGER());
    auto const* value  = hunger.mPtr;
    return value && value->mCurrentValue < value->mCurrentMaxValue;
}

void FoodBehavior::addSaturation(Player& player, float amount) {
    if (amount == 0.0f) return;

    auto attribute = player.getMutableAttribute(Player::SATURATION());
    if (!attribute.mContext->mAttributeMap) return;

    if (auto* instance = attribute.mInstance->mPtr) {
        instance->addBuff(SaturationBuff{amount}, attribute.mContext);
    }
}

bool FoodBehavior::tryStartUse(ItemOnUseResult& result, ItemStack& item, Player& player) {
    auto const food = FoodComponent::get(item);
    if (!food) return false;

    if (!item.isNull() && canEat(player, *food)) {
        player.startUsingItem(item, item.mItem->getMaxUseDuration(&item));
        result.mWasUsed           = true;
        result.mStartUsingHandled = true;
    }

    return true;
}

int FoodBehavior::getHealing(Food const& food, std::string_view actorType) {
    if (actorType.starts_with("minecraft:")) actorType.remove_prefix(10);

    int const multiplier = actorType == "wolf" || actorType == "nautilus" || actorType == "zombie_nautilus" ? 2 : 1;
    return static_cast<int>(
        std::min<std::int64_t>(static_cast<std::int64_t>(food.mNutrition) * multiplier, std::numeric_limits<int>::max())
    );
}

} // namespace companion
