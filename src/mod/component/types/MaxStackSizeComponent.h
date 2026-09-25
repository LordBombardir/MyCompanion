#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:max_stack_size=<1..99>
class MaxStackSizeComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view kId = "max_stack_size";

    MaxStackSizeComponent() : IntRangeComponent(1, 99) {}

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static std::optional<int> get(ItemStackBase const& stack) { return readInt(stack, kId); }
};

} // namespace companion
