#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Item rarity tiers corresponding to Java Edition item rarities.
 */
enum class Rarity { Common, Uncommon, Rare, Epic };

/**
 * @brief Item rarity component `minecraft:rarity` (Java Edition 1.20.5+).
 *
 * @details Controls the rarity tier of the item, modifying the default color formatting
 * of the item's hover name and tooltip:
 * - `common`: White (`§f`)
 * - `uncommon`: Yellow (`§e`)
 * - `rare`: Aqua (`§b`)
 * - `epic`: Light Purple (`§d`)
 * Hooked via `ItemStackBase::getColorFormat`.
 *
 * ### Supported parameters:
 * - `<string>` (string):
 *   One of the predefined rarity names: `"common"`, `"uncommon"`, `"rare"`, `"epic"`.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s stick[rarity=epic]
 * /give @s iron_sword[rarity=rare]
 * @endcode
 */
class RarityComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "rarity";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_NDAPI static std::optional<Rarity> get(ItemStackBase const& stack);

    MYCOMPANION_NDAPI static std::optional<Rarity> parse(std::string_view name);

    MYCOMPANION_NDAPI static std::string_view name(Rarity rarity);
};

} // namespace companion
