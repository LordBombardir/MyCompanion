#pragma once

#include "mod/component/ItemComponent.h"

#include <limits>

namespace companion {

// minecraft:max_damage=<1..32767> (Bedrock stores damage as short)
class MaxDamageComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view kId = "max_damage";

    MaxDamageComponent() : IntRangeComponent(1, std::numeric_limits<short>::max()) {}

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static std::optional<int> get(ItemStackBase const& stack) { return readInt(stack, kId); }
};

} // namespace companion
