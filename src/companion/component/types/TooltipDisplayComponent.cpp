#include "companion/component/types/TooltipDisplayComponent.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <fmt/format.h>

namespace companion {

ll::Expected<CompoundTagVariant> TooltipDisplayComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) {
        return ll::makeStringError("expected a compound {hide_tooltip:<bool>, hidden_components:[<id>...]}");
    }

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "hide_tooltip" && key != "hidden_components") {
            return ll::makeStringError(fmt::format("unknown field '{}'", key));
        }
    }

    bool               hideTooltip = false;
    CompoundTagVariant hidden      = CompoundTagVariant::array();

    if (auto const* hide = nbt::find(tag, "hide_tooltip")) {
        auto result = nbt::toBool(*hide, "hide_tooltip");
        if (!result) {
            return ll::forwardError(result.error());
        }

        hideTooltip = *result;
    }

    if (auto const* components = nbt::find(tag, "hidden_components")) {
        if (!components->is_array()) {
            return ll::makeStringError("hidden_components: expected a list of component ids");
        }

        for (auto const& element : components->get<ListTag>()) {
            auto name = nbt::toString(CompoundTagVariant{element}, "hidden_components[]");
            if (!name) {
                return ll::forwardError(name.error());
            }

            if (!Identifier::isValid(*name)) {
                return ll::makeStringError(fmt::format("hidden_components: invalid identifier '{}'", *name));
            }

            hidden.push_back(std::move(*name));
        }
    }

    CompoundTagVariant result   = CompoundTagVariant::object();
    result["hide_tooltip"]      = hideTooltip;
    result["hidden_components"] = std::move(hidden);
    return result;
}

std::optional<TooltipDisplay> TooltipDisplayComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value || !value->is_object()) {
        return std::nullopt;
    }

    auto const&    tag = value->get<CompoundTag>();
    TooltipDisplay result;

    if (auto const* hide = nbt::find(tag, "hide_tooltip")) {
        result.hideTooltip = nbt::toBool(*hide, "hide_tooltip").value_or(false);
    }

    if (auto const* components = nbt::find(tag, "hidden_components"); components && components->is_array()) {
        for (auto const& element : components->get<ListTag>()) {
            CompoundTagVariant const id{element};
            if (id.is_string()) {
                result.hiddenComponents.emplace_back(id.get<StringTag>());
            }
        }
    }

    return result;
}

} // namespace companion
