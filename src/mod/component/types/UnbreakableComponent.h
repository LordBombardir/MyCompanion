#pragma once

#include "mod/component/ItemComponent.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

// minecraft:unbreakable={} — the item does not lose durability.
class UnbreakableComponent final : public UnitComponent {
public:
    static constexpr std::string_view kId = "unbreakable";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override {
        UnitComponent::apply(stack, value);
        stack.setUnbreakable(true);
    }

    void remove(ItemStackBase& stack) const override {
        UnitComponent::remove(stack);
        stack.setUnbreakable(false);
    }

    [[nodiscard]] static bool has(ItemStackBase const& stack) { return isPresent(stack, kId); }
};

} // namespace companion
