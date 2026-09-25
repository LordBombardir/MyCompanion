#pragma once

#include "mod/component/ItemComponent.h"

namespace companion {

// minecraft:custom_name=<text component>. Stored in the vanilla custom name (flattened to "§" codes).
class CustomNameComponent final : public TextValueComponent {
public:
    static constexpr std::string_view kId = "custom_name";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    void remove(ItemStackBase& stack) const override;
};

} // namespace companion
