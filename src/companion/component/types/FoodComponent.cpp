#include "companion/component/types/FoodComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <cmath>
#include <limits>

namespace companion {

namespace {

ll::Expected<Food> parseFood(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("food: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "nutrition" && key != "saturation" && key != "can_always_eat") {
            return ll::makeStringError("food: unknown field " + key);
        }
    }

    auto const* nutrition  = nbt::find(data, "nutrition");
    auto const* saturation = nbt::find(data, "saturation");
    if (!nutrition || !saturation) {
        return ll::makeStringError("food: nutrition and saturation are required");
    }

    auto amount = nbt::toInt(*nutrition, "food.nutrition", 0, std::numeric_limits<int>::max());
    if (!amount) return ll::forwardError(amount.error());

    auto restored = nbt::toFloat(*saturation, "food.saturation");
    if (!restored || !std::isfinite(*restored)) {
        return ll::makeStringError("food.saturation: expected a finite number");
    }

    Food result{*amount, *restored};
    if (auto const* alwaysEat = nbt::find(data, "can_always_eat")) {
        auto flag = nbt::toBool(*alwaysEat, "food.can_always_eat");
        if (!flag) {
            return ll::forwardError(flag.error());
        }

        result.mCanAlwaysEat = *flag;
    }

    return result;
}

} // namespace

ll::Expected<CompoundTagVariant> FoodComponent::normalize(CompoundTagVariant const& raw) const {
    auto food = parseFood(raw);
    if (!food) return ll::forwardError(food.error());
    CompoundTag result;
    result["nutrition"]      = food->mNutrition;
    result["saturation"]     = FloatTag{food->mSaturation};
    result["can_always_eat"] = food->mCanAlwaysEat;
    return CompoundTagVariant{std::move(result)};
}

std::optional<Food> FoodComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value) return std::nullopt;
    auto food = parseFood(*value);
    return food ? std::optional<Food>{*food} : std::nullopt;
}

} // namespace companion
