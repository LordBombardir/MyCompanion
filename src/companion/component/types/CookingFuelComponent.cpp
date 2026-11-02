#include "companion/component/types/CookingFuelComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <array>
#include <cmath>
#include <limits>
#include <utility>

namespace companion {

namespace {

constexpr std::array kTimes{
    std::pair{"time_bamboo",                 50   },
    std::pair{"time_blaze_rod",              2400 },
    std::pair{"time_boats",                  1200 },
    std::pair{"time_coal",                   1600 },
    std::pair{"time_coal_block",             16000},
    std::pair{"time_dried_kelp_block",       4001 },
    std::pair{"time_dry_plants",             100  },
    std::pair{"time_hanging_signs",          800  },
    std::pair{"time_lava_bucket",            20000},
    std::pair{"time_roots",                  300  },
    std::pair{"time_wood_blocks",            300  },
    std::pair{"time_wood_items_extra_small", 100  },
    std::pair{"time_wood_items_large",       200  },
    std::pair{"time_wood_items_small",       300  },
    std::pair{"time_wood_slabs",             150  },
    std::pair{"time_wool",                   100  },
    std::pair{"time_wool_carpets",           67   },
    std::pair{"time_wool_slabs",             50   },
};

std::optional<CookingNumber> parseNumber(CompoundTagVariant const& raw) {
    if (!raw.is_string()) {
        auto number = nbt::toFloat(raw, "cooking number");
        if (!number || !std::isfinite(*number)) return std::nullopt;

        return CookingNumber{*number};
    }

    std::string_view name = raw.get<StringTag>();
    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    if (!name.starts_with("cooking/")) return std::nullopt;

    name.remove_prefix(8);

    CookingNumber result;
    result.mProviderId = "minecraft:cooking/" + std::string(name);
    for (auto const& [id, value] : kTimes) {
        if (name == id) {
            result.mValue              = static_cast<float>(value);
            result.mHalveInFastFurnace = true;
            return result;
        }
    }
    if (name == "speed_default") result.mDefaultSpeed = true;
    else if (name == "normal_burn_time_reduction_factor" || name == "normal_speed_multiplier") result.mValue = 1;
    else if (name == "fast_burn_time_reduction_factor" || name == "fast_speed_multiplier") result.mValue = 2;
    else return std::nullopt;
    return result;
}

std::optional<CookingFuel> parseFields(CompoundTag const& data) {
    auto const* burn  = nbt::find(data, "burn_time");
    auto const* speed = nbt::find(data, "speed_multiplier");

    auto b = burn ? parseNumber(*burn) : std::nullopt;
    auto s = speed ? parseNumber(*speed) : std::nullopt;
    if (!b || !s) return std::nullopt;

    CookingFuel result{*b, *s};
    for (bool fast : {false, true}) {
        if (static_cast<double>(b->resolve(fast)) > CookingFuel::kMaxBurnTicks) {
            return std::nullopt;
        }

        double const multiplier = result.speed(fast);
        if (std::ceil(200.0 / multiplier) > std::numeric_limits<int>::max()) {
            return std::nullopt;
        }
    }

    return result;
}

} // namespace

float CookingNumber::resolve(bool fastFurnace) const {
    if (mDefaultSpeed) return fastFurnace ? 2.0f : 1.0f;
    return mHalveInFastFurnace && fastFurnace ? mValue / 2.0f : mValue;
}

int CookingFuel::burnTicks(bool fastFurnace) const {
    double const value = mBurnTime.resolve(fastFurnace);
    if (value <= 0) return 0;

    return static_cast<int>(std::floor(value + 0.5));
}

float CookingFuel::speed(bool fastFurnace) const {
    auto const value = mSpeedMultiplier.resolve(fastFurnace);
    return value > 0 ? value : 1.0f;
}

int CookingFuel::recipeTicks(bool fastFurnace) const {
    return static_cast<int>(std::max(1.0, std::ceil(200.0 / speed(fastFurnace))));
}

ll::Expected<CompoundTagVariant> CookingFuelComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) return ll::makeStringError("cooking_fuel: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "burn_time" && key != "speed_multiplier") {
            return ll::makeStringError("cooking_fuel: unknown field " + key);
        }
    }

    auto parsed = parseFields(data);
    if (!parsed) {
        return ll::makeStringError(
            "cooking_fuel: required finite burn_time/speed_multiplier or supported providers exceed native ranges"
        );
    }

    CompoundTag result;
    result["burn_time"] = parsed->mBurnTime.mProviderId.empty() ? CompoundTagVariant{FloatTag{parsed->mBurnTime.mValue}}
                                                                : CompoundTagVariant{parsed->mBurnTime.mProviderId};
    result["speed_multiplier"] = parsed->mSpeedMultiplier.mProviderId.empty()
                                   ? CompoundTagVariant{FloatTag{parsed->mSpeedMultiplier.mValue}}
                                   : CompoundTagVariant{parsed->mSpeedMultiplier.mProviderId};

    return CompoundTagVariant{std::move(result)};
}

std::optional<CookingFuel> CookingFuelComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    return value && value->is_object() ? parseFields(value->get<CompoundTag>()) : std::nullopt;
}

} // namespace companion
