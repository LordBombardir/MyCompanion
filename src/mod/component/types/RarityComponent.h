#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

enum class Rarity { Common, Uncommon, Rare, Epic };

// minecraft:rarity=common|uncommon|rare|epic
class RarityComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "rarity";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    [[nodiscard]] static std::optional<Rarity> get(ItemStackBase const& stack);

    [[nodiscard]] static std::optional<Rarity> parse(std::string_view name);
};

} // namespace companion
