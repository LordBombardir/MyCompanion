#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include "companion/component/behavior/UseCooldown/CooldownCategory.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

UseCooldownBehavior::UseCooldownBehavior(ItemStackBase const& stack)
: mCooldown(UseCooldownComponent::get(stack)),
  mCategory(
      mCooldown ? HashedString(qualifyCooldownCategory(
                      mCooldown->cooldownGroup ? *mCooldown->cooldownGroup : stack.getRawNameId()
                  ))
                : HashedString()
  ) {}

bool UseCooldownBehavior::hasCooldown() const { return mCooldown.has_value(); }

HashedString const& UseCooldownBehavior::getCategory() const { return mCategory; }

int UseCooldownBehavior::getDurationTicks() const {
    if (!mCooldown || !std::isfinite(mCooldown->seconds) || mCooldown->seconds <= 0.0f) return 0;

    return static_cast<int>(std::clamp(
        std::round(static_cast<double>(mCooldown->seconds) * 20.0),
        1.0,
        static_cast<double>(std::numeric_limits<int>::max())
    ));
}

bool UseCooldownBehavior::isBlocked(Player& player) const {
    return mCooldown && player.getItemCooldownLeft(mCategory) > 0;
}

void UseCooldownBehavior::start(Player& player, bool updateClient) const {
    if (auto const ticks = getDurationTicks(); ticks > 0) {
        player.startItemCooldown(mCategory, ticks, updateClient);
    }
}

} // namespace companion
