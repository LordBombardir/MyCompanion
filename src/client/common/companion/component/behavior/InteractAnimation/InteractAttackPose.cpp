#include "companion/component/behavior/InteractAnimation/InteractAttackPose.h"

#include "companion/component/behavior/InteractAnimation/InteractPoseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

#include <ll/api/base/Containers.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/RenderParams.h>
#include <mc/world/actor/animation/ActorAnimationControllerPlayer.h>
#include <mc/world/actor/animation/ActorAnimationControllerStatePlayer.h>
#include <mc/world/actor/animation/ActorAnimationInfo.h>
#include <mc/world/actor/animation/ActorAnimationPlayer.h>
#include <mc/world/actor/animation/ActorSkeletalAnimationPlayer.h>
#include <mc/world/actor/animation/AnimationComponent.h>

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <string_view>

namespace companion {

struct InteractAttackReplacement {
    InteractAnimationType mType;
    std::string_view      mSource;
    std::string_view      mTarget;
};

static constexpr std::array<InteractAttackReplacement, 4> InteractAttackReplacements{
    InteractAttackReplacement{
                              InteractAnimationType::Whack,
                              "animation.player.melee_spear_attack",              "animation.player.attack.rotations"
    },
    InteractAttackReplacement{
                              InteractAnimationType::Whack,
                              "animation.player.first_person.melee_spear_attack", "animation.player.first_person.attack_rotation"
    },
    InteractAttackReplacement{
                              InteractAnimationType::Stab,
                              "animation.player.attack.rotations",                "animation.player.melee_spear_attack"
    },
    InteractAttackReplacement{
                              InteractAnimationType::Stab,
                              "animation.player.first_person.melee_spear_attack", "animation.player.first_person.melee_spear_hold"
    },
};

static constexpr std::array<std::string_view, 2> InteractFirstPersonAttacks{
    "animation.player.first_person.attack_rotation",
    "animation.player.first_person.attack_rotation_item",
};

class InteractAttackReplacementScope final {
public:
    InteractAttackReplacementScope(Actor const& actor, InteractAttackPose::Bones const& bones)
    : mActor(&actor),
      mBones(&bones),
      mPrevious(mCurrent) {
        mCurrent = this;
    }

    ~InteractAttackReplacementScope() { mCurrent = mPrevious; }

    InteractAttackReplacementScope(InteractAttackReplacementScope const&)            = delete;
    InteractAttackReplacementScope& operator=(InteractAttackReplacementScope const&) = delete;

    static bool contains(Actor const& actor, InteractAttackPose::Bones const& bones) {
        for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
            if (scope->mActor == &actor && scope->mBones == &bones) return true;
        }

        return false;
    }

private:
    Actor const*                     mActor;
    InteractAttackPose::Bones const* mBones;
    InteractAttackReplacementScope*  mPrevious;

    static thread_local InteractAttackReplacementScope* mCurrent;
};

thread_local InteractAttackReplacementScope* InteractAttackReplacementScope::mCurrent = nullptr;

static std::shared_ptr<ActorAnimationPlayer> findAttack(AnimationComponent& owner, std::string_view name) {
    std::vector<std::shared_ptr<ActorAnimationPlayer>> pending;
    ll::SmallDenseSet<ActorAnimationPlayer const*>     visited;
    auto const enqueue = [&](std::shared_ptr<ActorAnimationPlayer> const& player) {
        if (player && visited.insert(player.get()).second) pending.push_back(player);
    };

    std::vector<std::shared_ptr<ActorAnimationPlayer>> const& roots = owner.mComponentAnimationPlayers;
    for (auto const& root : roots) {
        enqueue(root);
    }

    while (!pending.empty()) {
        auto player = std::move(pending.back());
        pending.pop_back();

        switch (player->getAnimationType()) {
        case ActorAnimationType::SkeletalAnimation:
            if (player->getRawName().getString() == name) return player;
            break;
        case ActorAnimationType::AnimationController: {
            auto const& controller = static_cast<ActorAnimationControllerPlayer const&>(*player);

            std::vector<std::shared_ptr<ActorAnimationControllerStatePlayer>> const& states =
                controller.mAnimationControllerStatePlayers;
            for (auto const& state : states) {
                enqueue(state);
            }
            break;
        }
        case ActorAnimationType::AnimationControllerState: {
            auto const& state = static_cast<ActorAnimationControllerStatePlayer const&>(*player);

            std::vector<std::shared_ptr<ActorAnimationPlayer>> const& children = state.mAnimationPlayers;
            for (auto const& child : children) {
                enqueue(child);
            }
            break;
        }
        default:
            break;
        }
    }
    return nullptr;
}

bool InteractAttackPose::usesOffhandStab(ActorSkeletalAnimationPlayer const& animation, RenderParams& params) {
    Actor* actor = params.mActor;
    if (!actor || !actor->isPlayer()) return false;

    try {
        auto const state = InteractSwingOperation::state(static_cast<Mob const&>(*actor));
        if (!state || state->mHand != HandSlot::Offhand || state->mAnimation.mType != InteractAnimationType::Stab)
            return false;

        ActorSkeletalAnimationPtr const& data = animation.mAnimationData;

        std::shared_ptr<ActorAnimationInfo> const& info = data.mActorAnimationInfoPtr;
        if (!info) return false;

        HashedString const& name = info->mName;
        return name.getString() == "animation.player.melee_spear_attack";
    } catch (...) {
        return false;
    }
}

bool InteractAttackPose::applyOverride(
    ActorSkeletalAnimationPlayer& animation,
    ApplyAnimationContext const&  context,
    RenderParams&                 params,
    Bones&                        bones,
    float                         weight
) {
    Actor* actor = params.mActor;
    if (!actor || !actor->isPlayer() || InteractAttackReplacementScope::contains(*actor, bones)) return false;

    std::shared_ptr<ActorAnimationPlayer> target;

    bool stab    = false;
    bool resting = false;
    try {
        auto const state = InteractSwingOperation::state(static_cast<Mob const&>(*actor));
        if (!state || state->mHand != HandSlot::Offhand) return false;

        ActorSkeletalAnimationPtr const& data = animation.mAnimationData;

        std::shared_ptr<ActorAnimationInfo> const& info = data.mActorAnimationInfoPtr;
        if (!info) return false;

        HashedString const& name = info->mName;
        if (state->mAnimation.mType == InteractAnimationType::Stab
            && std::find(InteractFirstPersonAttacks.begin(), InteractFirstPersonAttacks.end(), name.getString())
                   != InteractFirstPersonAttacks.end()) {
            resting = true;
        }

        if (!resting) {
            auto const found = std::find_if(
                InteractAttackReplacements.begin(),
                InteractAttackReplacements.end(),
                [&](auto const& entry) {
                    return state->mAnimation.mType == entry.mType && name.getString() == entry.mSource;
                }
            );
            if (found == InteractAttackReplacements.end()) return false;

            stab = found->mTarget == "animation.player.melee_spear_attack";

            AnimationComponent* owner = params.mAnimationComponent;
            if (!owner) return false;

            RenderParams const& parent = owner->mRenderParams;
            if (parent.mActor != actor) return false;

            // Keep the main hand's controller/hold pose intact. Resolve only the
            // corresponding attack player from this actor's current animation graph.
            InteractAttackReplacementScope const lookup(*actor, bones);
            // Native findAnimation does not retrieve nested skeletal leaves. Walk
            // all controller states, including inactive ones, by their SDK types.
            target = findAttack(*owner, found->mTarget);
            if (!target || target.get() == &animation || target->getRawName().getString() != found->mTarget) {
                return false;
            }
        }
    } catch (...) {
        return false;
    }

    InteractAttackReplacementScope const applying(*actor, bones);
    if (resting) {
        auto& root = InteractPoseContext::rootParams(params);

        InteractPoseContext const rootRest(root, HandSlot::Offhand, InteractPoseContext::Mode::FirstPersonRest);
        InteractPoseContext const localRest(params, HandSlot::Offhand, InteractPoseContext::Mode::FirstPersonRest);
        if (!InteractPoseContext::hasFirstPersonRestInputs(root)
            || !InteractPoseContext::hasFirstPersonRestInputs(params)) {
            return false;
        }

        // Preserve native resting offsets (including short arms). Re-entry is
        // guarded so the original player evaluates once with neutral inputs;
        // only the separate offhand item matrix supplies the thrust.
        animation.applyToPose(context, params, bones, weight);
        return true;
    }

    std::optional<InteractPoseContext> rootStab;
    std::optional<InteractPoseContext> localStab;
    if (stab) {
        auto& root = InteractPoseContext::rootParams(params);

        rootStab.emplace(root, HandSlot::Offhand);
        localStab.emplace(params, HandSlot::Offhand);
        if (!InteractPoseContext::hasStabInputs(root, HandSlot::Offhand)
            || !InteractPoseContext::hasStabInputs(params, HandSlot::Offhand)) {
            return false;
        }
    }

    // Propagate evaluation failures without retrying the original attack on a
    // pose that may already contain part of the replacement's contribution.
    target->applyToPose(context, params, bones, weight);
    return true;
}

} // namespace companion
