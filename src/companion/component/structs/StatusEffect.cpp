#include "companion/component/structs/StatusEffect.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/StatusEffectId.h"

#include <limits>

namespace companion {

ll::Expected<StatusEffect> StatusEffect::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("status effect: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "id" && key != "duration" && key != "amplifier" && key != "ambient" && key != "show_particles"
            && key != "show_icon") {
            return ll::makeStringError("status effect: unsupported Bedrock field " + key);
        }
    }

    auto const* id = nbt::find(data, "id");

    auto parsedId = id && id->is_string() ? StatusEffectId::parse(id->get<StringTag>()) : std::nullopt;
    if (!parsedId) return ll::makeStringError("status effect.id: expected a supported Bedrock effect ID");

    StatusEffect result;
    result.mId = *parsedId;
    if (auto const* duration = nbt::find(data, "duration")) {
        auto ticks = nbt::toInt(*duration, "duration", -1, std::numeric_limits<int>::max());
        if (!ticks) {
            return ll::forwardError(ticks.error());
        }

        result.mDuration = *ticks;
    }

    if (auto const* amplifier = nbt::find(data, "amplifier")) {
        auto level = nbt::toInt(*amplifier, "amplifier", 0, 255);
        if (!level) {
            return ll::forwardError(level.error());
        }

        result.mAmplifier = *level;
    }

    for (auto const& [name, target] : {
             std::pair{"ambient",        &result.mAmbient      },
             std::pair{"show_particles", &result.mShowParticles}
    }) {
        if (auto const* flag = nbt::find(data, name)) {
            auto parsed = nbt::toBool(*flag, name);
            if (!parsed) {
                return ll::forwardError(parsed.error());
            }

            *target = *parsed;
        }
    }

    result.mShowIcon = result.mShowParticles;
    if (auto const* icon = nbt::find(data, "show_icon")) {
        auto parsed = nbt::toBool(*icon, "show_icon");
        if (!parsed) {
            return ll::forwardError(parsed.error());
        }

        result.mShowIcon = *parsed;
    }

    return result;
}

CompoundTag StatusEffect::toNbt() const {
    CompoundTag result;
    result["id"]             = "minecraft:" + std::string(StatusEffectId::name(mId));
    result["duration"]       = mDuration;
    result["amplifier"]      = mAmplifier;
    result["ambient"]        = mAmbient;
    result["show_particles"] = mShowParticles;
    result["show_icon"]      = mShowIcon;
    return result;
}

} // namespace companion
