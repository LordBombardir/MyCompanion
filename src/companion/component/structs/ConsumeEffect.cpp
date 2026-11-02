#include "companion/component/structs/ConsumeEffect.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/SoundEventNbt.h"
#include "companion/component/util/StatusEffectId.h"

#include <cmath>
#include <type_traits>

namespace companion {

namespace {

bool hasOnly(CompoundTag const& data, std::initializer_list<std::string_view> fields) {
    for (auto const& [key, value] : data.mTags) {
        if (key == "type") continue;

        bool found = false;
        for (auto field : fields) found |= key == field;

        if (!found) return false;
    }

    return true;
}

ll::Expected<MobEffectIds> parseEffectId(CompoundTagVariant const& raw) {
    auto effect = raw.is_string() ? StatusEffectId::parse(raw.get<StringTag>()) : std::nullopt;
    if (!effect) {
        return ll::makeStringError("effects: expected Bedrock effect IDs; Java registry tags are unavailable");
    }

    return *effect;
}

} // namespace

ll::Expected<ConsumeEffect> ConsumeEffect::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("consume effect: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    auto const* type = nbt::find(data, "type");
    if (!type || !type->is_string()) return ll::makeStringError("consume effect.type: expected a string");

    std::string_view name = type->get<StringTag>();
    if (name.starts_with("minecraft:")) name.remove_prefix(10);

    if (name == "clear_all_effects" && hasOnly(data, {})) return ConsumeEffect{ClearStatusEffects{}};
    if (name == "apply_effects" && hasOnly(data, {"effects", "probability"})) {
        auto const* entries = nbt::find(data, "effects");
        if (!entries || !entries->is_array()) return ll::makeStringError("apply_effects.effects: expected a list");

        ApplyStatusEffects result;
        for (auto const& entry : entries->get<ListTag>()) {
            auto effect = StatusEffect::parse(entry);
            if (!effect) {
                return ll::forwardError(effect.error());
            }

            result.mEffects.push_back(std::move(*effect));
        }

        if (auto const* probability = nbt::find(data, "probability")) {
            auto rawNumber = nbt::asNumber(*probability);
            auto value     = nbt::toFloat(*probability, "probability");
            if (!rawNumber || !std::isfinite(*rawNumber) || *rawNumber < 0.0 || *rawNumber > 1.0 || !value) {
                return ll::makeStringError("probability: expected a finite number in [0, 1]");
            }

            result.mProbability = *value;
        }

        return ConsumeEffect{std::move(result)};
    }

    if (name == "remove_effects" && hasOnly(data, {"effects"})) {
        auto const* entries = nbt::find(data, "effects");
        if (!entries) {
            return ll::makeStringError("remove_effects.effects: required");
        }

        RemoveStatusEffects result;
        if (entries->is_array()) {
            for (auto const& entry : entries->get<ListTag>()) {
                auto effect = parseEffectId(entry);
                if (!effect) return ll::forwardError(effect.error());

                result.mEffects.push_back(*effect);
            }
        } else {
            auto effect = parseEffectId(*entries);
            if (!effect) return ll::forwardError(effect.error());
            result.mEffects.push_back(*effect);
        }

        return ConsumeEffect{std::move(result)};
    }

    if (name == "teleport_randomly" && hasOnly(data, {"diameter"})) {
        TeleportRandomly result;
        if (auto const* diameter = nbt::find(data, "diameter")) {
            auto rawNumber = nbt::asNumber(*diameter);
            auto value     = nbt::toFloat(*diameter, "diameter");
            if (!rawNumber || !std::isfinite(*rawNumber) || *rawNumber < 0.0
                || *rawNumber > TeleportRandomly::kMaxDiameter || !value) {
                return ll::makeStringError("diameter: expected a finite number in [0, 2147483520]");
            }

            result.mDiameter = *value;
        }

        return ConsumeEffect{result};
    }

    if (name == "play_sound" && hasOnly(data, {"sound"})) {
        auto const* sound = nbt::find(data, "sound");
        if (!sound) return ll::makeStringError("play_sound.sound: required");

        auto parsed = SoundEventNbt::parse(*sound);
        if (!parsed) return ll::forwardError(parsed.error());

        return ConsumeEffect{PlayConsumeSound{std::move(*parsed)}};
    }

    return ll::makeStringError("consume effect: unsupported type or fields for Bedrock");
}

CompoundTag ConsumeEffect::toNbt() const {
    CompoundTag result;

    std::visit(
        [&](auto const& value) {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, ApplyStatusEffects>) {
                result["type"] = "minecraft:apply_effects";

                auto effects = CompoundTagVariant::array();
                for (auto const& effect : value.mEffects) {
                    effects.push_back(effect.toNbt());
                }

                result["effects"]     = std::move(effects);
                result["probability"] = FloatTag{value.mProbability};
            } else if constexpr (std::is_same_v<T, RemoveStatusEffects>) {
                result["type"] = "minecraft:remove_effects";

                auto effects = CompoundTagVariant::array();
                for (auto effect : value.mEffects) {
                    effects.push_back("minecraft:" + std::string(StatusEffectId::name(effect)));
                }

                result["effects"] = std::move(effects);
            } else if constexpr (std::is_same_v<T, ClearStatusEffects>) {
                result["type"] = "minecraft:clear_all_effects";
            } else if constexpr (std::is_same_v<T, TeleportRandomly>) {
                result["type"]     = "minecraft:teleport_randomly";
                result["diameter"] = FloatTag{value.mDiameter};
            } else if constexpr (std::is_same_v<T, PlayConsumeSound>) {
                result["type"]  = "minecraft:play_sound";
                result["sound"] = SoundEventNbt::write(value.mSound);
            }
        },
        mValue
    );
    return result;
}

} // namespace companion
