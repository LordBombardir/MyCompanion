#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:glider={} — the item lets its wearer glide (together with a matching equippable slot).
class GliderComponent final : public UnitComponent {
public:
    static constexpr std::string_view kId = "glider";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static bool has(ItemStackBase const& stack) { return isPresent(stack, kId); }
};

} // namespace companion
