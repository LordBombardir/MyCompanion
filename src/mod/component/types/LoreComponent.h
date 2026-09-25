#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:lore=[<text component>...] (max 256 lines). Stored in the vanilla custom lore.
class LoreComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "lore";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    void remove(ItemStackBase& stack) const override;
};

} // namespace companion
