#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:damage=<0..32767>. Stored in the vanilla damage value.
class DamageComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view kId = "damage";

    DamageComponent();

    [[nodiscard]] std::string_view getId() const override { return kId; }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    void remove(ItemStackBase& stack) const override;
};

} // namespace companion
