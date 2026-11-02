#include "companion/component/types/DeathProtectionComponent.h"

#include "companion/component/util/NbtUtils.h"

namespace companion {

ll::Expected<DeathProtection> DeathProtection::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("death_protection: expected a compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "death_effects") return ll::makeStringError("death_protection: unknown field " + key);
    }

    DeathProtection result;
    if (auto const* effects = nbt::find(tag, "death_effects")) {
        if (!effects->is_array()) return ll::makeStringError("death_effects: expected a list");

        for (auto const& entry : effects->get<ListTag>()) {
            auto effect = ConsumeEffect::parse(entry);
            if (!effect) return ll::forwardError(effect.error());

            result.mDeathEffects.push_back(std::move(*effect));
        }
    }

    return result;
}

CompoundTag DeathProtection::toNbt() const {
    CompoundTag result;

    auto effects = CompoundTagVariant::array();
    for (auto const& effect : mDeathEffects) {
        effects.push_back(effect.toNbt());
    }

    result["death_effects"] = std::move(effects);
    return result;
}

ll::Expected<CompoundTagVariant> DeathProtectionComponent::normalize(CompoundTagVariant const& raw) const {
    auto protection = DeathProtection::parse(raw);
    if (!protection) return ll::forwardError(protection.error());

    return CompoundTagVariant{protection->toNbt()};
}

std::optional<DeathProtection> DeathProtectionComponent::get(ItemStackBase const& stack) {
    auto const* raw = read(stack, kId);
    if (!raw) return std::nullopt;

    auto protection = DeathProtection::parse(*raw);
    return protection ? std::optional<DeathProtection>{std::move(*protection)} : std::nullopt;
}

} // namespace companion
