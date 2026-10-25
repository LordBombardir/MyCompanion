#include "companion/component/types/UseCooldownComponent.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <cmath>
#include <fmt/format.h>

namespace companion {

ll::Expected<CompoundTagVariant> UseCooldownComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) {
        return ll::makeStringError("expected a compound {seconds:<float>, cooldown_group:<id>}");
    }

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "seconds" && key != "cooldown_group") {
            return ll::makeStringError(fmt::format("unknown field '{}'", key));
        }
    }

    auto const* seconds = nbt::find(tag, "seconds");
    if (!seconds) {
        return ll::makeStringError("missing field 'seconds'");
    }

    auto secondsValue = nbt::toFloat(*seconds, "seconds");
    if (!secondsValue) {
        return ll::forwardError(secondsValue.error());
    }

    if (!std::isfinite(*secondsValue) || !(*secondsValue > 0.0f)) {
        return ll::makeStringError("seconds: must be finite and positive");
    }

    CompoundTagVariant result = CompoundTagVariant::object();
    result["seconds"]         = CompoundTagVariant{FloatTag{*secondsValue}};

    if (auto const* group = nbt::find(tag, "cooldown_group")) {
        auto groupValue = nbt::toString(*group, "cooldown_group");
        if (!groupValue) {
            return ll::forwardError(groupValue.error());
        }

        if (!Identifier::isValid(*groupValue)) {
            return ll::makeStringError(fmt::format("cooldown_group: invalid identifier '{}'", *groupValue));
        }

        result["cooldown_group"] = std::move(*groupValue);
    }

    return result;
}

std::optional<UseCooldown> UseCooldownComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value || !value->is_object()) {
        return std::nullopt;
    }

    auto const& tag     = value->get<CompoundTag>();
    auto const* seconds = nbt::find(tag, "seconds");
    if (!seconds) {
        return std::nullopt;
    }

    auto const secondsValue = nbt::asNumber(*seconds);
    if (!secondsValue || !std::isfinite(*secondsValue) || *secondsValue <= 0.0) {
        return std::nullopt;
    }

    UseCooldown result{static_cast<float>(*secondsValue), std::nullopt};
    if (auto const* group = nbt::find(tag, "cooldown_group"); group && group->is_string()) {
        result.cooldownGroup = std::string{group->get<StringTag>()};
    }

    return result;
}

} // namespace companion
