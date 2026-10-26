#pragma once

#include <optional>
#include <string>

class ItemStackBase;

namespace companion {

class ProfileBehavior final {
public:
    static bool isPlayerHead(ItemStackBase const& stack);

    static std::optional<std::string> getHeadName(ItemStackBase const& stack);
};
} // namespace companion
