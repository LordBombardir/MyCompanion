#include "companion/component/types/CompostableComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <array>
#include <cmath>
#include <utility>

namespace companion {

namespace {

using Provider = Compostable::Provider;
constexpr std::array kProviders{
    std::pair{"compostable/always_add_one", Provider::AlwaysAddOne},
    std::pair{"compostable/low",            Provider::Low         },
    std::pair{"compostable/low_medium",     Provider::LowMedium   },
    std::pair{"compostable/medium",         Provider::Medium      },
    std::pair{"compostable/medium_high",    Provider::MediumHigh  },
};

std::optional<Compostable> parseLayers(CompoundTagVariant const& value) {
    if (value.is_string()) {
        std::string_view name = value.get<StringTag>();
        if (name.starts_with("minecraft:")) name.remove_prefix(10);

        for (auto const& [id, provider] : kProviders) {
            if (name == id) return Compostable{provider};
        }

        return std::nullopt;
    }

    auto number = nbt::toFloat(value, "layers");
    if (!number || !std::isfinite(*number)) return std::nullopt;

    return Compostable{Provider::Constant, *number};
}

} // namespace

bool Compostable::usesRandom(int currentLevel) const {
    return currentLevel > 0 && mProvider != Provider::Constant && mProvider != Provider::AlwaysAddOne;
}

int Compostable::resolveLayers(int currentLevel, int randomPercent) const {
    if (mProvider == Provider::Constant) {
        if (mLayers <= 0.0f) return 0;
        if (mLayers >= 7.0f) return 7;
        return static_cast<int>(std::floor(static_cast<double>(mLayers) + 0.5));
    }

    if (currentLevel == 0 || mProvider == Provider::AlwaysAddOne) return 1;

    int chance = 0;
    switch (mProvider) {
    case Provider::Low:
        chance = 30;
        break;
    case Provider::LowMedium:
        chance = 50;
        break;
    case Provider::Medium:
        chance = 65;
        break;
    case Provider::MediumHigh:
        chance = 85;
        break;
    default:
        break;
    }

    return randomPercent < chance ? 1 : 0;
}

ll::Expected<CompoundTagVariant> CompostableComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) return ll::makeStringError("compostable: expected a compound");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "layers") {
            return ll::makeStringError("compostable: unknown field " + key);
        }
    }

    auto const* layers = nbt::find(data, "layers");

    auto parsed = layers ? parseLayers(*layers) : std::nullopt;
    if (!parsed) return ll::makeStringError("compostable.layers: expected a finite number or a supported provider ID");

    CompoundTag result;
    if (parsed->mProvider == Provider::Constant) {
        result["layers"] = FloatTag{parsed->mLayers};
    } else {
        for (auto const& [name, provider] : kProviders) {
            if (provider == parsed->mProvider) {
                result["layers"] = "minecraft:" + std::string(name);
            }
        }
    }

    return CompoundTagVariant{std::move(result)};
}

std::optional<Compostable> CompostableComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value || !value->is_object()) return std::nullopt;

    auto const* layers = nbt::find(value->get<CompoundTag>(), "layers");
    return layers ? parseLayers(*layers) : std::nullopt;
}

} // namespace companion
