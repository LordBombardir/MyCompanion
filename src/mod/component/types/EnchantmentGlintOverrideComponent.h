#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:enchantment_glint_override=<bool>
class EnchantmentGlintOverrideComponent final : public BoolComponent {
public:
    static constexpr std::string_view kId = "enchantment_glint_override";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static std::optional<bool> get(ItemStackBase const& stack) { return readBool(stack, kId); }
};

} // namespace companion
