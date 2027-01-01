#include "companion/component/types/RarityComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <fmt/format.h>

#include <array>
#include <utility>

namespace companion {

// clang-format off
static constexpr std::array<std::pair<std::string_view, Rarity>, 4> RarityEntries{{
    {"common",   Rarity::Common  },
    {"uncommon", Rarity::Uncommon},
    {"rare",     Rarity::Rare    },
    {"epic",     Rarity::Epic    },
}};
// clang-format on

std::optional<Rarity> RarityComponent::parse(std::string_view name) {
    for (auto const& [rarityName, rarity] : RarityEntries) {
        if (rarityName == name) {
            return rarity;
        }
    }

    return std::nullopt;
}

std::string_view RarityComponent::name(Rarity rarity) {
    for (auto const& [rarityName, value] : RarityEntries) {
        if (value == rarity) {
            return rarityName;
        }
    }

    return {};
}

ll::Expected<CompoundTagVariant> RarityComponent::normalize(CompoundTagVariant const& raw) const {
    auto name = nbt::toString(raw, "value");
    if (!name) {
        return ll::forwardError(name.error());
    }

    if (!parse(*name)) {
        return ll::makeStringError(fmt::format("unknown rarity '{}', expected common|uncommon|rare|epic", *name));
    }

    return CompoundTagVariant{std::move(*name)};
}

std::optional<Rarity> RarityComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, Id);
    if (!value || !value->is_string()) {
        return std::nullopt;
    }

    return parse(std::string_view{value->get<StringTag>()});
}

} // namespace companion
