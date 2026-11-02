#include "companion/component/behavior/CookingFuel/FurnaceCookingContext.h"

#include "companion/component/types/CookingFuelComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/SaveContext.h>
#include <mc/world/level/block/actor/FurnaceBlockActor.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace companion {

namespace {

constexpr std::string_view          kStateKey = "mycompanion:cooking_fuel";
thread_local FurnaceCookingContext* sCurrent  = nullptr;

std::optional<CompoundTag> snapshot(ItemStackBase const& item) {
    if (item.isNull()) return std::nullopt;
    auto saved = item.save(SaveContext{});

    if (!saved) return std::nullopt;
    (*saved)["Count"] = ByteTag{1};

    return std::move(*saved);
}

int scaledProgress(int elapsed, int target, int interval) {
    if (target <= 0 || interval <= 0) return 0;
    return static_cast<int>((static_cast<std::int64_t>(elapsed) * interval) / target);
}

} // namespace

FurnaceCookingContext::FurnaceCookingContext(FurnaceBlockActor& furnace) : mFurnace(furnace), mPrevious(sCurrent) {
    if (auto state = readState(furnace)) {
        mManaged = true;
        mState   = std::move(*state);
    } else if (CookingFuelComponent::get(furnace.getItem(FurnaceBlockActor::SlotFuel))) {
        mManaged = true;

        mState.mFuelSpeed = 200.0f / std::max(1, furnace.mBurnInterval);
        if (furnace.mCookingProgress > 0 && furnace.mBurnInterval > 1) {
            mState.mIngredient = snapshot(furnace.getItem(FurnaceBlockActor::SlotIngredient));
            if (mState.mIngredient) {
                mState.mTargetTicks  = furnace.mBurnInterval;
                mState.mElapsedTicks = std::min(furnace.mCookingProgress, furnace.mBurnInterval - 1);
            }
        }
    }

    sCurrent = this;
}

FurnaceCookingContext::~FurnaceCookingContext() { sCurrent = mPrevious; }

std::optional<FurnaceCookingContext::State> FurnaceCookingContext::readState(CompoundTag const& data) {
    auto const* version = nbt::find(data, "version");
    if (!version || nbt::asInteger(*version) != std::optional<std::int64_t>{1}) return std::nullopt;

    auto const* rawSpeed   = nbt::find(data, "fuel_speed");
    auto const* rawTarget  = nbt::find(data, "target");
    auto const* rawElapsed = nbt::find(data, "elapsed");
    if (!rawSpeed || !rawTarget || !rawElapsed) return std::nullopt;

    auto speed   = nbt::toFloat(*rawSpeed, "fuel_speed");
    auto target  = nbt::toInt(*rawTarget, "target", 0, std::numeric_limits<int>::max());
    auto elapsed = nbt::toInt(*rawElapsed, "elapsed", 0, std::numeric_limits<int>::max() - 1);
    if (!speed || !std::isfinite(*speed) || *speed <= 0 || std::ceil(200.0 / *speed) > std::numeric_limits<int>::max()
        || !target || !elapsed || (*target == 0 ? *elapsed != 0 : *elapsed >= *target)) {
        return std::nullopt;
    }

    State state{*speed, *target, *elapsed};
    if (auto const* input = nbt::find(data, "ingredient"); input && input->is_object()) {
        state.mIngredient = input->get<CompoundTag>();
    }

    if (*target > 0 && !state.mIngredient) return std::nullopt;
    return state;
}

std::optional<FurnaceCookingContext::State> FurnaceCookingContext::readState(FurnaceBlockActor const& furnace) {
    auto const& item = furnace.mLastFuelItem.get();
    if (!item.mUserData) return std::nullopt;

    auto const* data = nbt::find(*item.mUserData, kStateKey);
    return data && data->is_object() ? readState(data->get<CompoundTag>()) : std::nullopt;
}

CompoundTag FurnaceCookingContext::writeState(State const& state) {
    CompoundTag data;
    data["version"]    = 1;
    data["fuel_speed"] = FloatTag{state.mFuelSpeed};
    data["target"]     = state.mTargetTicks;
    data["elapsed"]    = state.mElapsedTicks;
    if (state.mIngredient) data["ingredient"] = *state.mIngredient;

    return data;
}

void FurnaceCookingContext::storeState(FurnaceBlockActor& furnace, State const& state) {
    auto& item = furnace.mLastFuelItem.get();
    if (!item.mUserData) item.mUserData = std::make_unique<CompoundTag>();
    (*item.mUserData)[kStateKey] = writeState(state);
}

void FurnaceCookingContext::prepareProgress() {
    if (!mManaged || !mSawEligibility) return;
    int const interval = mFurnace.mBurnInterval;

    if (interval <= 1) return;
    if (mState.mTargetTicks == 0 && mCanCook && mInput) {
        mState.mTargetTicks = static_cast<int>(std::max(1.0, std::ceil(200.0 / mState.mFuelSpeed)));
        mState.mIngredient  = *mInput;
        mStartedRecipe      = true;
    }

    int const  progress       = scaledProgress(mState.mElapsedTicks, mState.mTargetTicks, interval);
    bool const lastTick       = mState.mTargetTicks > 0 && mState.mElapsedTicks + 1 >= mState.mTargetTicks;
    mFurnace.mCookingProgress = lastTick ? interval - 1 : std::clamp(progress, 0, interval - 2);
}

void FurnaceCookingContext::onCanBurn(FurnaceBlockActor& furnace, bool allowed) {
    auto* context = sCurrent;
    if (!context || &context->mFurnace != &furnace || context->mSawEligibility) return;

    context->mSawEligibility = true;
    context->mCanCook        = allowed;
    if (!context->mManaged) return;

    context->mInput = snapshot(furnace.getItem(FurnaceBlockActor::SlotIngredient));
    if (!context->mInput || !context->mState.mIngredient || !context->mInput->equals(*context->mState.mIngredient)) {
        context->mState.mTargetTicks  = 0;
        context->mState.mElapsedTicks = 0;
        context->mState.mIngredient.reset();
    }

    context->prepareProgress();
}

void FurnaceCookingContext::selectFuel(float speed) {
    mState.mFuelSpeed = speed;
    if (mStartedRecipe && mState.mElapsedTicks == 0) mState.mTargetTicks = 0;

    prepareProgress();
}

std::optional<float> FurnaceCookingContext::burnDuration(ItemStackBase const& item, float interval) {
    auto fuel = CookingFuelComponent::get(item);
    if (fuel && item.isNull()) return 0.0f;

    return fuel ? std::optional<float>(static_cast<float>(fuel->burnTicks(interval < 200))) : std::nullopt;
}

void FurnaceCookingContext::onFuelConsumed(ItemStackBase const& item, float interval, float duration) {
    if (!(duration > 0) || item.isNull()) return;

    auto  fuel    = CookingFuelComponent::get(item);
    auto* context = sCurrent;
    if (context && context->mSawEligibility && context->mCanCook && context->mFurnace.mLitTime == 0) {
        if (fuel) context->mManaged = true;
        if (context->mManaged) {
            if (!context->mInput) {
                context->mInput = snapshot(context->mFurnace.getItem(FurnaceBlockActor::SlotIngredient));
            }

            context->selectFuel(fuel ? fuel->speed(interval < 200) : 200.0f / std::max(1.0f, interval));
        }
    }
}

void FurnaceCookingContext::finish() {
    if (!mManaged || !mSawEligibility) return;

    if (mCanCook && mFurnace.mLitTime > 0 && mState.mTargetTicks > 0) {
        ++mState.mElapsedTicks;
        if (mState.mElapsedTicks >= mState.mTargetTicks) {
            mState.mTargetTicks  = 0;
            mState.mElapsedTicks = 0;
            mState.mIngredient.reset();
        }
    } else {
        mState.mElapsedTicks = std::max(0, mState.mElapsedTicks - 2);
        if (mState.mElapsedTicks == 0) {
            mState.mTargetTicks = 0;
            mState.mIngredient.reset();
        }
    }

    mFurnace.mCookingProgress = std::clamp(
        scaledProgress(mState.mElapsedTicks, mState.mTargetTicks, mFurnace.mBurnInterval),
        0,
        std::max(0, mFurnace.mBurnInterval - 1)
    );

    if (mFurnace.mLitTime <= 0 && mState.mTargetTicks == 0) {
        auto& last = mFurnace.mLastFuelItem.get();
        if (last.mUserData && last.mUserData->mTags.erase(std::string(kStateKey)) > 0) {
            mFurnace.setChanged();
        }
    } else {
        storeState(mFurnace, mState);
        mFurnace.setChanged();
    }
}

void FurnaceCookingContext::save(FurnaceBlockActor const& furnace, CompoundTag& tag) {
    auto state = readState(furnace);
    tag.mTags.erase(std::string(kStateKey));

    if (!state) return;
    auto data = writeState(*state);

    data["lit_time"]     = furnace.mLitTime;
    data["lit_duration"] = furnace.mLitDuration;
    tag[kStateKey]       = std::move(data);
}

void FurnaceCookingContext::load(FurnaceBlockActor& furnace, CompoundTag const& tag) {
    auto& last = furnace.mLastFuelItem.get();
    if (last.mUserData) last.mUserData->mTags.erase(std::string(kStateKey));

    auto const* value = nbt::find(tag, kStateKey);
    if (!value || !value->is_object()) return;

    auto const& data = value->get<CompoundTag>();

    auto state = readState(data);

    auto const* rawLit      = nbt::find(data, "lit_time");
    auto const* rawDuration = nbt::find(data, "lit_duration");
    if (!state || !rawLit || !rawDuration) return;

    auto lit      = nbt::toInt(*rawLit, "lit_time", 0, CookingFuel::kMaxBurnTicks);
    auto duration = nbt::toInt(*rawDuration, "lit_duration", 0, CookingFuel::kMaxBurnTicks);

    if (!lit || !duration || *lit > *duration) return;

    furnace.mLitTime         = *lit;
    furnace.mLitDuration     = *duration;
    furnace.mCookingProgress = scaledProgress(state->mElapsedTicks, state->mTargetTicks, furnace.mBurnInterval);
    storeState(furnace, *state);
}

} // namespace companion
