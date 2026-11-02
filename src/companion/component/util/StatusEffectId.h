#pragma once

#include <mc/world/effect/MobEffectIds.h>

#include <optional>
#include <string_view>

namespace companion {

class StatusEffectId final {
public:
    [[nodiscard]] static std::optional<MobEffectIds> parse(std::string_view name);
    [[nodiscard]] static std::string_view            name(MobEffectIds effect);
};

} // namespace companion
