#include "companion/component/behavior/KineticWeapon/KineticWeaponUseContext.h"

namespace companion {

thread_local KineticWeaponUseContext* KineticWeaponUseContext::mCurrent = nullptr;

KineticWeaponUseContext::KineticWeaponUseContext(Player const& player, HandSlot hand)
: mPlayer(&player),
  mHand(hand),
  mPrevious(mCurrent) {
    mCurrent = this;
}

std::optional<HandSlot> KineticWeaponUseContext::hand(Player const* player) {
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (!player || scope->mPlayer == player) return scope->mHand;
    }
    return std::nullopt;
}

KineticWeaponUseContext::~KineticWeaponUseContext() { mCurrent = mPrevious; }

void KineticWeaponUseContext::markUsed(Player const& player) {
    for (auto* context = mCurrent; context; context = context->mPrevious) {
        if (context->mPlayer == &player) {
            context->mUsed = true;
            // Item::use and GameMode::useItem both carry the hand. A successful
            // inner use must also reach the enclosing GameMode result.
        }
    }
}

} // namespace companion
