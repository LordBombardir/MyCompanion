#pragma once

#include "mod/component/ItemComponent.h"

#include <string>

namespace companion {

struct UseCooldown {
    float                      seconds;
    std::optional<std::string> cooldownGroup; // std::nullopt => the item's own id is the group
};

// minecraft:use_cooldown={seconds:<float>, cooldown_group:<id>}
class UseCooldownComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "use_cooldown";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    [[nodiscard]] static std::optional<UseCooldown> get(ItemStackBase const& stack);
};

} // namespace companion
