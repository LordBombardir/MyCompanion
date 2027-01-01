#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTag.h>

#include <optional>

class FurnaceBlockActor;
class ItemStackBase;

namespace companion {

ll::Expected<> enableCookingFuelRuntime();
void           disableCookingFuelRuntime();

class FurnaceCookingContext final {
public:
    explicit FurnaceCookingContext(FurnaceBlockActor& furnace);
    ~FurnaceCookingContext();
    FurnaceCookingContext(FurnaceCookingContext const&)            = delete;
    FurnaceCookingContext& operator=(FurnaceCookingContext const&) = delete;

    void                                      finish();
    static void                               onCanBurn(FurnaceBlockActor& furnace, bool allowed);
    [[nodiscard]] static std::optional<float> burnDuration(ItemStackBase const& item, float interval);
    static void                               onFuelConsumed(ItemStackBase const& item, float interval, float duration);
    static void                               save(FurnaceBlockActor const& furnace, CompoundTag& tag);
    static void                               load(FurnaceBlockActor& furnace, CompoundTag const& tag);

private:
    struct State {
        float                      mFuelSpeed    = 1;
        int                        mTargetTicks  = 0;
        int                        mElapsedTicks = 0;
        std::optional<CompoundTag> mIngredient;
    };

    static std::optional<State>               readState(CompoundTag const& data);
    [[nodiscard]] static std::optional<State> readState(FurnaceBlockActor const& furnace);
    static void                               storeState(FurnaceBlockActor& furnace, State const& state);
    [[nodiscard]] static CompoundTag          writeState(State const& state);
    void                                      prepareProgress();
    void                                      selectFuel(float speed);

    FurnaceBlockActor&         mFurnace;
    FurnaceCookingContext*     mPrevious;
    State                      mState;
    bool                       mManaged        = false;
    bool                       mSawEligibility = false;
    bool                       mCanCook        = false;
    bool                       mStartedRecipe  = false;
    std::optional<CompoundTag> mInput;
};

} // namespace companion
