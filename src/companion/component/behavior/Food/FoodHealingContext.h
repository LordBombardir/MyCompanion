#pragma once

#include <mc/legacy/ActorUniqueID.h>

#include <optional>

class Actor;

namespace companion {

class FoodHealingContext final {
public:
    FoodHealingContext(ActorUniqueID actor, int nutrition);
    ~FoodHealingContext();

    FoodHealingContext(FoodHealingContext const&)            = delete;
    FoodHealingContext& operator=(FoodHealingContext const&) = delete;

    [[nodiscard]] static std::optional<int> getHealing(Actor const& actor);

private:
    ActorUniqueID       mActor;
    int                 mNutrition;
    FoodHealingContext* mPrevious;

    static thread_local FoodHealingContext* mCurrent;
};

} // namespace companion
