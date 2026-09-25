#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:repair_cost=<int >= 0>. Stored in the vanilla RepairCost.
class RepairCostComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view kId = "repair_cost";

    RepairCostComponent();

    [[nodiscard]] std::string_view getId() const override { return kId; }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    void remove(ItemStackBase& stack) const override;
};

} // namespace companion
