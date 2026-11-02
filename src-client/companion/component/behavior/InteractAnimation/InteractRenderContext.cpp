#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include "companion/runtime/context/RenderItemContext.h"

#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

#include <algorithm>
#include <atomic>
#include <cmath>

namespace companion {

namespace {
std::atomic_bool sEnabled = false;
}

std::shared_mutex                   InteractRenderContext::mMutex;
thread_local InteractRenderContext* InteractRenderContext::mCurrent = nullptr;

InteractRenderContext::InteractRenderContext(Player* player, ItemStack const& item, HandSlot hand)
: mLock(mMutex, std::defer_lock),
  mPrevious(mCurrent) {
    if (!mPrevious) mLock.lock();

    try {
        if (sEnabled.load() && player && (hand == HandSlot::Mainhand || hand == HandSlot::Offhand)) {
            auto const state   = InteractSwingOperation::state(*player);
            bool const hasItem = !item.isNull() && item.mItem;

            // Native attack progress also drives the main-hand legacy swing
            // when an offhand interaction started it. Suppress that legacy motion;
            // the offhand renderer owns a separate scoped item transform.
            mSuppressLegacy =
                state
                && (state->mAnimation.mType == InteractAnimationType::Stab
                    || (state->mAnimation.mType == InteractAnimationType::Whack && state->mHand == HandSlot::Offhand))
                && (hasItem || (hand == HandSlot::Mainhand && state->mHand == HandSlot::Offhand));
            if (mSuppressLegacy && hasItem && state->mHand == hand) {
                mPlayer   = player;
                mItem     = &item;
                mDuration = state->mAnimation.mDuration;
                mHand     = hand;
                mType     = state->mAnimation.mType;
            }
        }
    } catch (...) {
        mSuppressLegacy = false;
    }

    // Even an empty/nonnative inner render is a barrier for the outer actor.
    mCurrent = this;
}

InteractRenderContext::~InteractRenderContext() { mCurrent = mPrevious; }

bool InteractRenderContext::suppressLegacySwing() noexcept {
    return sEnabled.load() && mCurrent && mCurrent->mSuppressLegacy;
}

std::optional<InteractHandMotion> InteractRenderContext::motion(
    Actor const&     actor,
    ItemStack const& item,
    bool             mainHand,
    ItemContextFlags flags,
    float            frameAlpha
) {
    auto const hand = mainHand ? HandSlot::Mainhand : HandSlot::Offhand;
    if (!suppressLegacySwing() || mCurrent->mPlayer != &actor
        || RenderItemContext::original(mCurrent->mItem) != RenderItemContext::original(&item) || mCurrent->mHand != hand
        || (static_cast<unsigned>(flags) & static_cast<unsigned>(ItemContextFlags::FirstPersonPass)) == 0
        || !std::isfinite(frameAlpha)) {
        return std::nullopt;
    }

    auto const& player = *mCurrent->mPlayer;
    if (player.mRemoved || item.isNull() || !item.mItem) return std::nullopt;

    float const current = player.mAttackAnim;
    float const old     = player.mOAttackAnim;

    if (!std::isfinite(current) || !std::isfinite(old)) return std::nullopt;

    float delta = current - old;
    if (delta < 0.0f) delta += 1.0f;

    return InteractHandMotion::sample(
        mCurrent->mType,
        old + delta * std::clamp(frameAlpha, 0.0f, 1.0f),
        mCurrent->mDuration
    );
}

void InteractRenderContext::setEnabled(bool enabled) noexcept { sEnabled.store(enabled); }

std::unique_lock<std::shared_mutex> InteractRenderContext::lockRendering() { return std::unique_lock{mMutex}; }

} // namespace companion
