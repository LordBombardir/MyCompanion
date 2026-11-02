#include "companion/component/structs/KineticWeapon.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/SoundEventNbt.h"

#include <cmath>
#include <utility>

namespace companion {

namespace {

ll::Expected<float> finiteFloat(CompoundTagVariant const& raw, std::string const& path) {
    auto value = nbt::toFloat(raw, path);
    if (!value) return ll::forwardError(value.error());

    if (!std::isfinite(*value)) return ll::makeStringError(path + ": expected a finite float");
    return *value;
}

ll::Expected<KineticWeapon::Condition> parseCondition(CompoundTagVariant const& raw, std::string_view field) {
    std::string const path = "kinetic_weapon." + std::string(field);
    if (!raw.is_object()) return ll::makeStringError(path + ": expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "max_duration_ticks" && key != "min_speed" && key != "min_relative_speed") {
            return ll::makeStringError(path + ": unknown field " + key);
        }
    }

    auto const* duration = nbt::find(data, "max_duration_ticks");
    if (!duration) return ll::makeStringError(path + ".max_duration_ticks: required");

    auto ticks = nbt::toInt(*duration, path + ".max_duration_ticks", 0, KineticWeapon::kMaxDurationTicks);
    if (!ticks) return ll::forwardError(ticks.error());

    KineticWeapon::Condition result;
    result.mMaxDurationTicks = *ticks;
    for (auto const& [key, destination] : {
             std::pair<std::string_view, float*>{"min_speed",          &result.mMinSpeed        },
             {"min_relative_speed", &result.mMinRelativeSpeed}
    }) {
        if (auto const* value = nbt::find(data, key)) {
            auto parsed = finiteFloat(*value, path + "." + std::string(key));
            if (!parsed) {
                return ll::forwardError(parsed.error());
            }

            *destination = *parsed;
        }
    }

    return result;
}

} // namespace

CompoundTag KineticWeapon::Condition::toNbt() const {
    CompoundTag result;
    result["max_duration_ticks"] = mMaxDurationTicks;
    result["min_speed"]          = FloatTag{mMinSpeed};
    result["min_relative_speed"] = FloatTag{mMinRelativeSpeed};
    return result;
}

CompoundTag KineticWeapon::toNbt() const {
    CompoundTag result;
    result["delay_ticks"]       = mDelayTicks;
    result["forward_movement"]  = FloatTag{mForwardMovement};
    result["damage_multiplier"] = FloatTag{mDamageMultiplier};

    if (mDamageConditions) result["damage_conditions"] = mDamageConditions->toNbt();
    if (mDismountConditions) result["dismount_conditions"] = mDismountConditions->toNbt();
    if (mKnockbackConditions) result["knockback_conditions"] = mKnockbackConditions->toNbt();
    if (mSound) result["sound"] = SoundEventNbt::write(*mSound);
    if (mHitSound) result["hit_sound"] = SoundEventNbt::write(*mHitSound);

    return result;
}

ll::Expected<KineticWeapon> KineticWeapon::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("kinetic_weapon: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "delay_ticks" && key != "damage_conditions" && key != "dismount_conditions"
            && key != "knockback_conditions" && key != "forward_movement" && key != "damage_multiplier"
            && key != "sound" && key != "hit_sound") {
            return ll::makeStringError("kinetic_weapon: unknown field " + key);
        }
    }

    KineticWeapon result;
    if (auto const* value = nbt::find(data, "delay_ticks")) {
        auto ticks = nbt::toInt(*value, "kinetic_weapon.delay_ticks", 0, kMaxDelayTicks);
        if (!ticks) {
            return ll::forwardError(ticks.error());
        }

        result.mDelayTicks = *ticks;
    }

    for (auto const& [key, destination] : {
             std::pair<std::string_view, std::optional<Condition>*>{"damage_conditions",    &result.mDamageConditions   },
             {"dismount_conditions",  &result.mDismountConditions },
             {"knockback_conditions", &result.mKnockbackConditions}
    }) {
        if (auto const* value = nbt::find(data, key)) {
            auto parsed = parseCondition(*value, key);
            if (!parsed) {
                return ll::forwardError(parsed.error());
            }

            *destination = std::move(*parsed);
        }
    }

    for (auto const& [key, destination] : {
             std::pair<std::string_view, float*>{"forward_movement",  &result.mForwardMovement },
             {"damage_multiplier", &result.mDamageMultiplier}
    }) {
        if (auto const* value = nbt::find(data, key)) {
            auto parsed = finiteFloat(*value, "kinetic_weapon." + std::string(key));
            if (!parsed) {
                return ll::forwardError(parsed.error());
            }

            *destination = *parsed;
        }
    }

    for (auto const& [key, destination] : {
             std::pair<std::string_view, std::optional<SoundEvent>*>{"sound",     &result.mSound   },
             {"hit_sound", &result.mHitSound}
    }) {
        if (auto const* value = nbt::find(data, key)) {
            auto parsed = SoundEventNbt::parse(*value);
            if (!parsed || (parsed->mRange && !std::isfinite(*parsed->mRange))) {
                return ll::makeStringError("kinetic_weapon." + std::string(key) + ": invalid sound event");
            }

            *destination = std::move(*parsed);
        }
    }

    return result;
}

} // namespace companion
