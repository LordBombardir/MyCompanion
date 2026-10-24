#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include <cmath>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

UseCooldownBehavior::UseCooldownBehavior(ItemStackBase const& stack)
: mCooldown(UseCooldownComponent::get(stack)),
  mCategory(
      mCooldown
          ? (mCooldown->cooldownGroup ? HashedString(*mCooldown->cooldownGroup) : HashedString(stack.getRawNameId()))
          : HashedString()
  ) {}

bool UseCooldownBehavior::isBlocked(Player& player) const {
    return mCooldown && player.getItemCooldownLeft(mCategory) > 0;
}

void UseCooldownBehavior::start(Player& player) const {
    if (mCooldown) player.startItemCooldown(mCategory, static_cast<int>(std::round(mCooldown->seconds * 20.0f)), true);
}

} // namespace companion
