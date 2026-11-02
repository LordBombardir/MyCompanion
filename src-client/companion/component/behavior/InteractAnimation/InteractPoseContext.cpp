#include "companion/component/behavior/InteractAnimation/InteractPoseContext.h"

#include "companion/component/behavior/InteractAnimation/InteractStabMotion.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/util/MolangVariable.h>
#include <mc/util/MolangVariableMap.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/RenderParams.h>
#include <mc/world/actor/animation/AnimationComponent.h>

#include <span>
#include <string_view>

namespace companion {

namespace {

constexpr std::array<std::string_view, 11> kVariables{
    "variable.melee_spear_equipped",
    "variable.item_use_normalized",
    "variable.fp_melee_spear_attack_item_position_x",
    "variable.fp_melee_spear_attack_item_position_y",
    "variable.fp_melee_spear_attack_item_position_z",
    "variable.fp_melee_spear_attack_item_rotation_y",
    "variable.fp_melee_spear_attack_item_rotation_z",
    "variable.fp_melee_spear_attack_attachable_rotation_z",
    "variable.tp_melee_spear_attack_arm_rotation_x",
    "variable.tp_melee_spear_attack_item_rotation_x",
    "variable.tp_melee_spear_attack_attachable_position_z",
};

constexpr std::array<std::string_view, 2> kRestVariables{
    "variable.attack_time",
    "variable.first_person_item_rotation_factor",
};

MolangVariable* find(MolangVariableMap& variables, std::string_view name) {
    auto const index = MolangVariable::getVariableIndex(HashedString::computeHash(name));
    if (index == MolangVariableIndex::Unknown) {
        return nullptr;
    }

    return variables._getMolangVariable(index, MolangVariableMap::MissingVariableHandling::NoError);
}

} // namespace

thread_local InteractPoseContext* InteractPoseContext::mCurrent = nullptr;

InteractPoseContext::InteractPoseContext(RenderParams& params, HandSlot hand, Mode mode)
: mActor(params.mActor),
  mVariables(params.mVariables),
  mHand(hand),
  mMode(mode),
  mPrevious(mCurrent) {
    mCurrent = this;
    if (!mActor || !mVariables || !mActor->isPlayer()) return;

    for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
        if (scope->mActor == mActor && scope->mVariables == mVariables && scope->mHand == mHand && scope->mMode == mMode
            && scope->mCount) {
            return;
        }
    }

    try {
        auto const state = InteractSwingOperation::state(static_cast<Mob const&>(*mActor));

        // Controllers use the main-hand selection. An offhand override is
        // explicit and limited to a redirected attack or the main hand's rest pose.
        if (!state || state->mHand != mHand) return;

        bool const stab = state->mAnimation.mType == InteractAnimationType::Stab;
        bool const rest = mMode == Mode::FirstPersonRest;

        if (rest && (!stab || mHand != HandSlot::Offhand)) return;

        std::span<std::string_view const> const names =
            rest ? std::span<std::string_view const>{kRestVariables}
                 : std::span<std::string_view const>{kVariables}.first(stab ? kVariables.size() : std::size_t{1});

        auto const size = names.size();

        std::array<float, kVariables.size()> values{};
        if (stab && !rest) {
            auto const* attack = find(*mVariables, "variable.attack_time");
            if (!attack) return;

            MolangScriptArg const& attackValue = attack->mValue;
            if (attackValue.mType != MolangScriptArgType::Float) return;

            auto const motion = InteractStabMotion::sample(attackValue.mPOD.mFloat, state->mAnimation.mDuration);
            if (!motion) return;

            values = {
                1.0f,
                0.0f,
                motion->mFirstPersonOffset.x,
                motion->mFirstPersonOffset.y,
                motion->mFirstPersonOffset.z,
                motion->mFirstPersonYaw,
                motion->mFirstPersonRoll,
                motion->mFirstPersonAttachableRoll,
                motion->mThirdPersonArmPitch,
                motion->mThirdPersonItemPitch,
                motion->mThirdPersonAttachableZ
            };
        }

        // Resolve and copy every input before changing any of them. Missing
        // custom-pack variables cannot leave a partially selected spear pose.
        for (std::size_t i = 0; i < size; ++i) {
            auto* variable = find(*mVariables, names[i]);
            if (!variable) return;

            mSaved[i].mVariable = variable;
            mSaved[i].mValue.emplace(variable->mValue);

            MolangVariableSettings const&           settings    = variable->mSettings;
            std::unique_ptr<MolangScriptArg> const& publicValue = variable->mPublicValue;
            if (settings.mAccessSpecifier == MolangVariableSetting_AccessSpecifier::Public && publicValue) {
                mSaved[i].mPublicTarget = publicValue.get();
                mSaved[i].mPublicValue.emplace(*publicValue);
            }
        }

        for (std::size_t i = 0; i < size; ++i) {
            ++mCount;
            MolangScriptArg& arg = mSaved[i].mVariable->mValue;

            arg.mType = MolangScriptArgType::Float;
            arg.mPOD  = MolangScriptArgPOD{values[i]};
            if (auto* target = mSaved[i].mPublicTarget) {
                target->mType = MolangScriptArgType::Float;
                target->mPOD  = MolangScriptArgPOD{values[i]};
            }
        }

    } catch (...) {
        restore();
    }
}

InteractPoseContext::~InteractPoseContext() {
    restore();
    mCurrent = mPrevious;
}

bool InteractPoseContext::hasStabInputs(RenderParams& params, HandSlot hand) {
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (scope->mActor == params.mActor && scope->mVariables == params.mVariables && scope->mHand == hand
            && scope->mMode == Mode::Attack && scope->mCount == scope->mSaved.size())
            return true;
    }

    return false;
}

bool InteractPoseContext::hasFirstPersonRestInputs(RenderParams& params) {
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (scope->mActor == params.mActor && scope->mVariables == params.mVariables
            && scope->mHand == HandSlot::Offhand && scope->mMode == Mode::FirstPersonRest
            && scope->mCount == kRestVariables.size())
            return true;
    }

    return false;
}

RenderParams& InteractPoseContext::rootParams(RenderParams& params) {
    AnimationComponent* root = params.mRootAnimationComponent;
    if (!root) return params;

    RenderParams& parent = root->mRenderParams;
    // Child attachables read the root actor's public snapshot. A render of
    // another actor must not inherit an unrelated animation component's inputs.
    return parent.mActor == params.mActor && parent.mVariables ? parent : params;
}

void InteractPoseContext::restore() {
    while (mCount) {
        auto& saved = mSaved[--mCount];

        std::unique_ptr<MolangScriptArg> const& publicValue = saved.mVariable->mPublicValue;
        // Native code owns this allocation. If it replaced the snapshot during
        // evaluation, the previous target is no longer ours to restore through.
        if (saved.mPublicValue && publicValue.get() == saved.mPublicTarget) {
            *publicValue = std::move(*saved.mPublicValue);
        }

        saved.mPublicValue.reset();
        saved.mVariable->mValue = std::move(*saved.mValue);
        saved.mValue.reset();
    }
}

} // namespace companion
