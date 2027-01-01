#include "companion/component/types/FireworksComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

static ll::Expected<Fireworks> parseFireworks(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("expected a fireworks compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "flight_duration" && key != "explosions") {
            return ll::makeStringError("unknown fireworks field: " + key);
        }
    }

    Fireworks result;
    if (auto const* flight = nbt::find(tag, "flight_duration")) {
        auto parsed = nbt::toInt(*flight, "flight_duration", 0, 127);
        if (!parsed) return ll::forwardError(parsed.error());

        result.mFlightDuration = *parsed;
    }

    if (auto const* explosions = nbt::find(tag, "explosions")) {
        if (!explosions->is_array() || explosions->get<ListTag>().size() > 256) {
            return ll::makeStringError("explosions: expected at most 256 explosion compounds");
        }

        for (auto const& entry : explosions->get<ListTag>()) {
            auto parsed = FireworkExplosion::parse(entry);
            if (!parsed) return ll::forwardError(parsed.error());

            result.mExplosions.push_back(std::move(*parsed));
        }
    }

    return result;
}

static CompoundTag nativeData(Fireworks const& value) {
    CompoundTag native;
    native["Flight"] = ByteTag{static_cast<std::uint8_t>(value.mFlightDuration)};

    auto explosions = CompoundTagVariant::array();
    for (auto const& explosion : value.mExplosions) {
        explosions.push_back(explosion.toBedrockNbt());
    }

    native["Explosions"] = std::move(explosions);
    return native;
}

CompoundTagVariant Fireworks::toNbt() const {
    auto explosions = CompoundTagVariant::array();
    for (auto const& explosion : mExplosions) {
        explosions.push_back(explosion.toNbt());
    }

    CompoundTag result;
    result["flight_duration"] = IntTag{mFlightDuration};
    result["explosions"]      = std::move(explosions);
    return CompoundTagVariant{std::move(result)};
}

ll::Expected<CompoundTagVariant> FireworksComponent::normalize(CompoundTagVariant const& raw) const {
    auto parsed = parseFireworks(raw);
    if (!parsed) return ll::forwardError(parsed.error());

    return parsed->toNbt();
}

void FireworksComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    auto parsed = parseFireworks(value);
    if (!parsed) return;

    ItemComponent::apply(stack, value);
    (*stack.mUserData)["Fireworks"] = nativeData(*parsed);
}

void FireworksComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    if (stack.mUserData) stack.mUserData->mTags.erase("Fireworks");
}

std::optional<Fireworks> FireworksComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, Id);
    if (!value) return std::nullopt;

    auto parsed = parseFireworks(*value);
    return parsed ? std::optional(std::move(*parsed)) : std::nullopt;
}

std::optional<CompoundTagVariant> FireworksComponent::readValue(ItemStackBase const& stack) const {
    auto const* native = stack.mUserData ? nbt::find(*stack.mUserData, "Fireworks") : nullptr;

    auto stored = ItemComponent::readValue(stack);
    if (native && (!stored || !matchesValue(stack, *stored))) {
        return *native;
    }

    return stored;
}

bool FireworksComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    if (!stack.mUserData) return false;

    auto const* native = nbt::find(*stack.mUserData, "Fireworks");

    auto wanted = parseFireworks(expected);
    if (!native || !native->is_object() || !wanted) return false;

    if (read(stack, Id)) {
        auto stored = get(stack);
        if (!stored) return false;
        if (nativeData(*stored).equals(native->get<CompoundTag>()) && !ItemComponent::matchesValue(stack, expected))
            return false;
    }

    return nativeData(*wanted).equals(native->get<CompoundTag>());
}

} // namespace companion
