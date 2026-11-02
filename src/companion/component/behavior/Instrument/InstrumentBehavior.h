#pragma once

#include <optional>

class Item;
class ItemStack;

namespace companion {

class InstrumentBehavior final {
public:
    [[nodiscard]] static std::optional<int> durationOverride(Item const& item, ItemStack const& stack);
};

} // namespace companion
