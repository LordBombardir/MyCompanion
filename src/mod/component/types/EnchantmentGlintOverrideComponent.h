#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

/**
 * @brief Enchantment glint override component `minecraft:enchantment_glint_override` (Java Edition 1.20.5+).
 *
 * @details Forcibly controls whether the visual enchantment glint (foil animation) is displayed
 * on the item. Setting this to `true` gives unenchanted items the enchantment sheen; setting it
 * to `false` removes the sheen even if the item has enchantments.
 * Hooked via `ItemStackBase::isGlint`.
 *
 * ### Supported parameters:
 * - `<bool>` (bool):
 *   `true` to force display of the glint, `false` to suppress it.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s stick[enchantment_glint_override=true]
 * /give @s enchanted_golden_apple[enchantment_glint_override=false]
 * @endcode
 */
class EnchantmentGlintOverrideComponent final : public BoolComponent {
public:
    static constexpr std::string_view kId = "enchantment_glint_override";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static std::optional<bool> get(ItemStackBase const& stack) { return readBool(stack, kId); }
};

} // namespace companion
