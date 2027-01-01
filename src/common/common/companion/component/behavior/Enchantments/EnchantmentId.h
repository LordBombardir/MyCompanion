#pragma once

#include <mc/world/item/enchanting/Enchant.h>

#include <optional>
#include <string_view>

namespace companion {

class EnchantmentId final {
public:
    [[nodiscard]] static std::optional<Enchant::Type> fromName(std::string_view name);
    [[nodiscard]] static std::string_view             name(Enchant::Type type);
};

} // namespace companion
