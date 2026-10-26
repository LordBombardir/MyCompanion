#pragma once

#include <optional>
#include <string>

class ItemStackBase;

namespace companion {

class ItemNameBehavior final {
public:
    static std::optional<std::string> getName(ItemStackBase const& stack);
};

} // namespace companion
