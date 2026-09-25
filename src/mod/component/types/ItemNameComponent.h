#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:item_name=<text component> — default item name (not italic, unlike custom_name).
class ItemNameComponent final : public TextValueComponent {
public:
    static constexpr std::string_view kId = "item_name";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static CompoundTagVariant const* get(ItemStackBase const& stack) { return read(stack, kId); }
};

} // namespace companion
