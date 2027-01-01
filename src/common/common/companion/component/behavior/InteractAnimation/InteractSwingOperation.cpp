#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

#include "companion/component/types/InteractAnimationComponent.h"

#include <ll/api/base/Containers.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/effect/MobEffectInstance.h>
#include <mc/world/item/ItemStack.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <limits>
#include <mutex>

namespace companion {

struct InteractSwingEntry {
    WeakEntityRef      mOwner;
    InteractSwingState mState;
};

static std::atomic_bool                             sEnabled = false;
static std::mutex                                   sMutex;
static ll::DenseMap<Mob const*, InteractSwingEntry> sSwings;

class InteractSwingNativeDurationScope final {
public:
    explicit InteractSwingNativeDurationScope(Mob const& mob) : mMob(mob), mPrevious(mCurrent) { mCurrent = this; }
    ~InteractSwingNativeDurationScope() { mCurrent = mPrevious; }

    InteractSwingNativeDurationScope(InteractSwingNativeDurationScope const&)            = delete;
    InteractSwingNativeDurationScope& operator=(InteractSwingNativeDurationScope const&) = delete;

    [[nodiscard]] static bool contains(Mob const& mob) {
        for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
            if (&scope->mMob == &mob) return true;
        }

        return false;
    }

private:
    Mob const&                                            mMob;
    InteractSwingNativeDurationScope*                     mPrevious;
    static thread_local InteractSwingNativeDurationScope* mCurrent;
};

thread_local InteractSwingNativeDurationScope* InteractSwingNativeDurationScope::mCurrent = nullptr;

static bool isInteraction(ActorSwingSource source) {
    return source == ActorSwingSource::Build || source == ActorSwingSource::Interact
        || source == ActorSwingSource::UseItem || source == ActorSwingSource::ThrowItem;
}

static int modifiedDuration(Mob const& mob, int duration) {
    // Same precedence as Mob::getModifiedSwingDuration, with wide arithmetic
    // for the per-stack duration and a positive native tick-counter result.
    auto const digSpeed = [&](uint id) -> std::int64_t {
        auto const* effect = mob.getEffect(id);
        return effect ? static_cast<std::int64_t>(effect->mAmplifier) + 1 : 0;
    };

    std::int64_t result = duration;

    auto const speed = std::max(digSpeed(3), digSpeed(26));
    if (speed > 0) {
        result -= speed;
    } else if (auto const* fatigue = mob.getEffect(4)) {
        result += 2 * (static_cast<std::int64_t>(fatigue->mAmplifier) + 1);
    }

    return static_cast<int>(std::clamp<std::int64_t>(result, 1, std::numeric_limits<int>::max()));
}

static std::optional<InteractSwingState> snapshot(Mob& mob, ActorSwingSource source, HandSlot hand) {
    if (!sEnabled.load() || mob.mRemoved || !isInteraction(source)
        || (hand != HandSlot::Mainhand && hand != HandSlot::Offhand)) {
        return std::nullopt;
    }

    auto const& stack = mob.getItemInHandSlot(hand);
    if (stack.isNull() || !stack.mItem) {
        return std::nullopt;
    }

    auto animation = InteractAnimationComponent::get(stack);
    if (!animation) {
        return std::nullopt;
    }

    return InteractSwingState{*animation, hand, modifiedDuration(mob, animation->mDuration)};
}

thread_local InteractSwingOperation* InteractSwingOperation::mCurrent = nullptr;

bool InteractSwingState::isReplicable() const noexcept {
    return (mAnimation.mType == InteractAnimationType::Whack || mAnimation.mType == InteractAnimationType::Stab)
        && mAnimation.mDuration > 0 && mModifiedDuration > 0
        && (mHand == HandSlot::Mainhand || mHand == HandSlot::Offhand);
}

bool InteractSwingOperation::canReplicate(Mob const& mob, ActorSwingSource source, InteractSwingState const& state) {
    return state.isReplicable() && canReplicate(mob, source, state.mHand);
}

bool InteractSwingOperation::canReplicate(Mob const& mob, ActorSwingSource source, HandSlot hand) {
    return sEnabled.load() && !mob.mRemoved && mob.isClientSide() && isInteraction(source)
        && (hand == HandSlot::Mainhand || hand == HandSlot::Offhand);
}

InteractSwingOperation::InteractSwingOperation(Mob& mob, ActorSwingSource source, HandSlot hand)
: mMob(mob),
  mSource(source),
  mHand(hand),
  mPrevious(mCurrent) {
    if (sEnabled.load() && !mob.mRemoved) mOwner.emplace(mob.getEntityContext().getWeakRef());
    // Calling the native virtual swing reaches one of the exported hooks again.
    // Its operation must use the server snapshot, rather than decode a local
    // item or apply local effects a second time. Other starts form a barrier.
    for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
        if (&scope->mMob != &mMob) continue;
        if (scope->mReplicated && !scope->mSuperseded && scope->mSource == source && scope->mHand == hand) {
            mOwner      = scope->mOwner;
            mCandidate  = scope->mCandidate;
            mReplicated = true;
            mValidation = scope->mValidation;
        }

        break;
    }

    if (!mReplicated) {
        mCandidate = snapshot(mob, source, hand);
    }

    mCurrent = this;
}

InteractSwingOperation::InteractSwingOperation(
    Mob&                              mob,
    ActorSwingSource                  source,
    HandSlot                          hand,
    std::optional<InteractSwingState> state,
    std::function<bool()> const*      validation
)
: mMob(mob),
  mSource(source),
  mHand(hand),
  mCandidate(std::move(state)),
  mPrevious(mCurrent),
  mReplicated(true),
  mValidation(validation) {
    mOwner.emplace(mob.getEntityContext().getWeakRef());
    mCurrent = this;
}

InteractSwingOperation::~InteractSwingOperation() { mCurrent = mPrevious; }

std::optional<int> InteractSwingOperation::durationOverride(Mob const& mob, HandSlot hand) {
    if (InteractSwingNativeDurationScope::contains(mob)) return std::nullopt;

    auto const current = state(mob);
    return current && current->mHand == hand ? std::optional{current->mModifiedDuration} : std::nullopt;
}

int InteractSwingOperation::nativeDuration(Mob const& mob, HandSlot hand) {
    InteractSwingNativeDurationScope scope(mob);
    return readSwingDuration(mob, hand);
}

bool InteractSwingOperation::replaceState(
    Mob&                              mob,
    WeakEntityRef const&              owner,
    std::optional<InteractSwingState> state
) {
    if (!sEnabled.load() || mob.mRemoved || !mob.isClientSide() || (state && !state->isReplicable())) return false;
    auto entity = owner.tryUnwrap();
    if (!entity || &*entity != &mob) return false;
    {
        std::lock_guard lock(sMutex);
        if (!sEnabled.load()) return false;

        phmap::erase_if(sSwings, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
        if (state) {
            sSwings.insert_or_assign(&mob, InteractSwingEntry{owner, *state});
        } else {
            sSwings.erase(&mob);
        }
    }

    // A synchronous acknowledgement may arrive before the predicted native
    // call unwinds. Its older candidate must not overwrite the correction.
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (&scope->mMob == &mob) scope->mSuperseded = true;
    }

    return true;
}

bool InteractSwingOperation::shouldSuppress() const {
    // Keep a revoked replay as a barrier through the native hook. Falling back
    // to local equipment here would start an unrelated local animation after
    // the server session or original entity has already gone away.
    if (mReplicated && (!sEnabled.load() || !isCurrent())) return true;
    return sEnabled.load() && mCandidate && mCandidate->mAnimation.mType == InteractAnimationType::None;
}

bool InteractSwingOperation::isCurrent() const {
    if (!mOwner) return false;

    auto owner = mOwner->tryUnwrap();
    return owner && &*owner == &mMob && (!mValidation || (*mValidation)());
}

void InteractSwingOperation::finish(bool accepted) {
    if (!accepted || mSuperseded || !sEnabled.load() || !isCurrent()) return;
    for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
        if (&scope->mMob == &mMob) scope->mSuperseded = true;
    }

    std::lock_guard lock(sMutex);
    if (!sEnabled.load()) return;

    phmap::erase_if(sSwings, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
    if (mCandidate && !mMob.mRemoved) {
        sSwings.insert_or_assign(&mMob, InteractSwingEntry{*mOwner, *mCandidate});
    } else {
        sSwings.erase(&mMob);
    }
}

std::optional<InteractSwingState> InteractSwingOperation::state(Mob const& mob) {
    if (!sEnabled.load()) return std::nullopt;
    auto const swingingHand = mob.mSwingingHand.get();
    bool const finishing    = !swingingHand && mob.mAttackAnim == 0.0f && mob.mOAttackAnim > 0.0f;

    if (!mob.mRemoved && (swingingHand || finishing) && mob.mSwingTime >= -1) {
        // Native start sets the counter to -1 before sending packets/events.
        // During its initial eligibility check the old nonnegative counter still
        // uses the previous swing's duration. Other actors never inherit a scope.
        if (mob.mSwingTime < 0) {
            for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
                if (&scope->mMob == &mob && !scope->mSuperseded)
                    return scope->isCurrent() ? scope->mCandidate : std::nullopt;
            }
        }

        std::lock_guard lock(sMutex);

        auto const it = sSwings.find(&mob);
        if (it == sSwings.end()) return std::nullopt;

        auto owner = it->second.mOwner.tryUnwrap();
        if (owner && &*owner == &mob && (!swingingHand || *swingingHand == it->second.mState.mHand)) {
            return it->second.mState;
        }

        sSwings.erase(it);
        return std::nullopt;
    }

    std::lock_guard lock(sMutex);

    sSwings.erase(&mob);
    return std::nullopt;
}

ll::Expected<> enableInteractAnimationRuntime() {
    std::lock_guard lock(sMutex);
    if (sEnabled.load()) return {};

    sSwings.clear();
    sEnabled.store(true);
    return {};
}

void disableInteractAnimationRuntime() {
    sEnabled.store(false);
    std::lock_guard lock(sMutex);

    sSwings.clear();
}

} // namespace companion
