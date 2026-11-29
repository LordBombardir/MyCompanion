#include "companion/component/types/LoreComponent.h"

#include "companion/component/util/TextFormatter.h"

#include <mc/world/item/ItemStackBase.h>

#include <fmt/format.h>

#include <string>
#include <vector>

namespace companion {

ll::Expected<CompoundTagVariant> LoreComponent::normalize(CompoundTagVariant const& raw) const {
    constexpr size_t kMaxLines = 256;

    if (!raw.is_array()) {
        return ll::makeStringError("expected a list of text components");
    }

    auto const& list = raw.get<ListTag>();
    if (list.size() > kMaxLines) {
        return ll::makeStringError(fmt::format("too many lines: {} > {}", list.size(), kMaxLines));
    }

    for (size_t i = 0; i < list.size(); ++i) {
        if (auto result = TextFormatter::validate(CompoundTagVariant{list[i]}, fmt::format("[{}]", i)); !result) {
            return ll::forwardError(result.error());
        }
    }

    return raw;
}

void LoreComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    std::vector<std::string> lines;
    for (auto const& line : value.get<ListTag>()) {
        lines.push_back(TextFormatter::toLegacy(CompoundTagVariant{line}));
    }

    if (lines.empty()) {
        stack.clearCustomLore();
    } else {
        stack.setCustomLore(lines);
    }
}

void LoreComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    stack.clearCustomLore();
}

std::optional<CompoundTagVariant> LoreComponent::readValue(ItemStackBase const& stack) const {
    auto lines = stack.getCustomLore();
    if (lines.empty()) return ItemComponent::readValue(stack);

    auto result = CompoundTagVariant::array();
    for (auto& line : lines) {
        result.push_back(StringTag{std::move(line)});
    }

    return result;
}

bool LoreComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    if (!expected.is_array()) return false;

    std::vector<std::string> lines;
    for (auto const& line : expected.get<ListTag>()) {
        lines.push_back(TextFormatter::toLegacy(CompoundTagVariant{line}));
    }

    return stack.getCustomLore() == lines;
}

} // namespace companion
