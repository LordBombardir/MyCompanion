#include "companion/component/types/DyeComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <array>
#include <utility>

namespace companion {

namespace {

// Explicit enum values keep command names independent of Bedrock's palette order.
constexpr std::array<std::pair<std::string_view, ItemColor>, 16> kColors{
    {
     {"white", ItemColor::White},
     {"orange", ItemColor::Orange},
     {"magenta", ItemColor::Magenta},
     {"light_blue", ItemColor::LightBlue},
     {"yellow", ItemColor::Yellow},
     {"lime", ItemColor::Lime},
     {"pink", ItemColor::Pink},
     {"gray", ItemColor::Gray},
     {"light_gray", ItemColor::Silver},
     {"cyan", ItemColor::Cyan},
     {"purple", ItemColor::Purple},
     {"blue", ItemColor::Blue},
     {"brown", ItemColor::Brown},
     {"green", ItemColor::Green},
     {"red", ItemColor::Red},
     {"black", ItemColor::Black},
     }
};

} // namespace

std::optional<ItemColor> DyeComponent::parse(std::string_view name) {
    for (auto const& [entryName, color] : kColors) {
        if (entryName == name) return color;
    }

    return std::nullopt;
}

std::optional<std::string_view> DyeComponent::name(ItemColor color) {
    for (auto const& [name, entryColor] : kColors) {
        if (entryColor == color) return name;
    }

    return std::nullopt;
}

ll::Expected<CompoundTagVariant> DyeComponent::normalize(CompoundTagVariant const& raw) const {
    auto value = nbt::toString(raw, "dye");
    if (!value) return ll::forwardError(value.error());

    if (!parse(*value)) {
        return ll::makeStringError(
            "dye: expected "
            "white|orange|magenta|light_blue|yellow|lime|pink|gray|light_gray|cyan|purple|blue|brown|green|red|black"
        );
    }

    return CompoundTagVariant{std::move(*value)};
}

std::optional<ItemColor> DyeComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value || !value->is_string()) return std::nullopt;

    return parse(std::string_view{value->get<StringTag>()});
}

} // namespace companion
