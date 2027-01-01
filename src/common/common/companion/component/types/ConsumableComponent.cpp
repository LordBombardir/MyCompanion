#include "companion/component/types/ConsumableComponent.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/SoundEventNbt.h"

#include <array>
#include <cmath>
#include <limits>

namespace companion {

static constexpr std::array<std::string_view, 12> ConsumeAnimations{
    "none",
    "eat",
    "drink",
    "block",
    "bow",
    "spear",
    "crossbow",
    "spyglass",
    "toot_horn",
    "brush",
    "bundle",
    "trident"
};

int Consumable::durationTicks() const { return static_cast<int>(static_cast<double>(mConsumeSeconds) * 20.0); }

SharedTypes::Legacy::UseAnimation Consumable::nativeAnimation() const {
    using Native = SharedTypes::Legacy::UseAnimation;
    constexpr std::array NativeAnimations{
        Native::None,
        Native::Eat,
        Native::Drink,
        Native::Block,
        Native::Bow,
        Native::Spear,
        Native::Crossbow,
        Native::Spyglass,
        Native::GoatHorn,
        Native::Brush,
        Native::None,
        Native::Spear
    };
    return NativeAnimations[static_cast<std::size_t>(mAnimation)];
}

ll::Expected<Consumable> Consumable::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("consumable: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "consume_seconds" && key != "animation" && key != "sound" && key != "has_consume_particles"
            && key != "on_consume_effects") {
            return ll::makeStringError("consumable: unknown field " + key);
        }
    }

    Consumable result;
    if (auto const* seconds = nbt::find(data, "consume_seconds")) {
        auto rawNumber = nbt::asNumber(*seconds);
        auto number    = nbt::toFloat(*seconds, "consume_seconds");
        if (!rawNumber || !std::isfinite(*rawNumber) || *rawNumber < 0.0 || !number
            || static_cast<double>(*number) * 20.0 > std::numeric_limits<int>::max()) {
            return ll::makeStringError(
                "consume_seconds: expected a finite non-negative duration within INT32_MAX ticks"
            );
        }

        result.mConsumeSeconds = *number;
    }

    if (auto const* animation = nbt::find(data, "animation")) {
        if (!animation->is_string()) return ll::makeStringError("animation: expected a string");

        bool found = false;
        for (std::size_t i = 0; i < ConsumeAnimations.size(); ++i) {
            if (animation->get<StringTag>() == ConsumeAnimations[i]) {
                result.mAnimation = static_cast<ConsumeAnimation>(i);
                found             = true;
                break;
            }
        }

        if (!found) return ll::makeStringError("animation: unsupported consumption animation");
    }

    if (auto const* sound = nbt::find(data, "sound")) {
        auto parsed = SoundEventNbt::parse(*sound);
        if (!parsed) return ll::forwardError(parsed.error());

        result.mSound = std::move(*parsed);
    }

    if (auto const* particles = nbt::find(data, "has_consume_particles")) {
        auto enabled = nbt::toBool(*particles, "has_consume_particles");
        if (!enabled) return ll::forwardError(enabled.error());

        result.mHasConsumeParticles = *enabled;
    }

    if (auto const* effects = nbt::find(data, "on_consume_effects")) {
        if (!effects->is_array()) return ll::makeStringError("on_consume_effects: expected a list");

        for (auto const& entry : effects->get<ListTag>()) {
            auto effect = ConsumeEffect::parse(entry);
            if (!effect) return ll::forwardError(effect.error());

            result.mOnConsumeEffects.push_back(std::move(*effect));
        }
    }

    return result;
}

CompoundTag Consumable::toNbt() const {
    CompoundTag result;
    result["consume_seconds"]       = FloatTag{mConsumeSeconds};
    result["animation"]             = std::string(ConsumeAnimations[static_cast<std::size_t>(mAnimation)]);
    result["sound"]                 = SoundEventNbt::write(mSound);
    result["has_consume_particles"] = mHasConsumeParticles;

    auto effects = CompoundTagVariant::array();
    for (auto const& effect : mOnConsumeEffects) {
        effects.push_back(effect.toNbt());
    }

    result["on_consume_effects"] = std::move(effects);
    return result;
}

ll::Expected<CompoundTagVariant> ConsumableComponent::normalize(CompoundTagVariant const& raw) const {
    auto parsed = Consumable::parse(raw);
    if (!parsed) return ll::forwardError(parsed.error());

    return CompoundTagVariant{parsed->toNbt()};
}

std::optional<Consumable> ConsumableComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, Id);
    if (!value) return std::nullopt;

    auto parsed = Consumable::parse(*value);
    return parsed ? std::optional<Consumable>{std::move(*parsed)} : std::nullopt;
}

} // namespace companion
