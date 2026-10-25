#pragma once

#include "companion/component/types/UseCooldownComponent.h"

#include <mc/deps/core/string/HashedString.h>

class Player;

namespace companion {

// Snapshot before virtual item use can consume or replace the stack.
class UseCooldownBehavior final {
public:
    explicit UseCooldownBehavior(ItemStackBase const& stack);

    bool                hasCooldown() const;
    HashedString const& getCategory() const;
    int                 getDurationTicks() const;
    bool                isBlocked(Player& player) const;
    void                start(Player& player, bool updateClient = true) const;

private:
    std::optional<UseCooldown> mCooldown;
    HashedString               mCategory;
};

} // namespace companion
