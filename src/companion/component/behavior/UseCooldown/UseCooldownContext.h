#pragma once

#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include <ll/api/Expected.h>

class Item;

namespace companion {

ll::Expected<> registerCooldownCategoryHooks();
void           unregisterCooldownCategoryHooks();

// A scope owns the parsed settings: consuming the last item cannot invalidate them.
// The previous scope is restored for nested item actions and UI rendering.
class UseCooldownContext final {
public:
    UseCooldownContext(ItemStackBase const& stack, Player& player);
    ~UseCooldownContext();

    UseCooldownContext(UseCooldownContext const&)            = delete;
    UseCooldownContext& operator=(UseCooldownContext const&) = delete;

    static UseCooldownContext* find(Item const* item = nullptr, Player const* player = nullptr);

    UseCooldownBehavior const& getCooldown() const;
    bool                       matchesCategory(HashedString const& category) const;
    bool                       claimStart();

private:
    UseCooldownContext* mPrevious;
    Item const*         mItem;
    Player const*       mPlayer;
    UseCooldownBehavior mCooldown;
    HashedString        mNativeCategory;
    bool                mStarted = false;
};

} // namespace companion
