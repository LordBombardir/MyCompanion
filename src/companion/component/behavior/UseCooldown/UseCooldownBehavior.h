#pragma once

#include "companion/component/types/UseCooldownComponent.h"

#include <mc/deps/core/string/HashedString.h>

class Player;

namespace companion {

// Snapshot before Item::use can consume or replace the item.
class UseCooldownBehavior final {
public:
    explicit UseCooldownBehavior(ItemStackBase const& stack);

    bool isBlocked(Player& player) const;
    void start(Player& player) const;

private:
    std::optional<UseCooldown> mCooldown;
    HashedString               mCategory;
};

} // namespace companion
