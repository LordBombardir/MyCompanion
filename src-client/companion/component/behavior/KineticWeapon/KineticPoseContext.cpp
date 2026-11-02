#include "companion/component/behavior/KineticWeapon/KineticPoseContext.h"

#include "companion/component/behavior/KineticWeapon/KineticAnimationState.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"

#include <mc/client/renderer/BaseActorRenderContext.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/util/MolangVariable.h>
#include <mc/util/MolangVariableMap.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/RenderParams.h>

#include <string_view>

namespace companion {

namespace {

constexpr std::array<std::string_view, 13> kVariables{
    "variable.melee_spear_equipped",
    "variable.item_use_normalized",
    "variable.fp_melee_spear_use_item_position_x",
    "variable.fp_melee_spear_use_item_position_y",
    "variable.fp_melee_spear_use_item_position_z",
    "variable.fp_melee_spear_use_item_rotation_y",
    "variable.fp_melee_spear_use_item_rotation_z",
    "variable.fp_melee_spear_use_attachable_rotation_z",
    "variable.tp_melee_spear_use_arm_rotation_x",
    "variable.tp_melee_spear_use_arm_rotation_y",
    "variable.tp_melee_spear_use_arm_rotation_z",
    "variable.tp_melee_spear_use_item_rotation_x",
    "variable.tp_melee_spear_use_attachable_rotation_z",
};

} // namespace

thread_local KineticPoseContext* KineticPoseContext::mCurrent = nullptr;

KineticPoseContext::KineticPoseContext(RenderParams& params)
: mActor(params.mActor),
  mVariables(params.mVariables),
  mPrevious(mCurrent) {
    mCurrent = this;
    if (!isKineticWeaponRuntimeEnabled() || !mActor || !mVariables || !mActor->isPlayer() || mActor->mRemoved
        || !mActor->getStatusFlag(ActorFlags::Usingitem)) {
        return;
    }

    for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
        if (scope->mActor == mActor && scope->mVariables == mVariables && scope->mCount) {
            return;
        }
    }

    try {
        // Client flag replication owns this ECS timer for remote players too.
        // Do not infer elapsed time by subtracting INT_MAX use durations in float.
        auto const* context = params.mBaseActorRenderContext;
        float const alpha   = context ? context->getFrameAlpha(*mActor) : 0.0f;

        auto const motion = KineticAnimationState::motion(*mActor, params.mItemStackBasePtr, alpha);
        if (!motion) return;

        std::array<float, kVariables.size()> const values{
            1.0f,
            1.0f,
            motion->mFirstPersonOffset.x,
            motion->mFirstPersonOffset.y,
            motion->mFirstPersonOffset.z,
            motion->mFirstPersonYaw,
            motion->mFirstPersonRoll,
            motion->mFirstPersonAttachableRoll,
            motion->mThirdPersonArmRotation.x,
            motion->mThirdPersonArmRotation.y,
            motion->mThirdPersonArmRotation.z,
            motion->mThirdPersonItemPitch,
            motion->mThirdPersonAttachableRoll
        };

        // First- and third-person controllers have different variable maps.
        // Only the selection gates are required in both; a missing first-person
        // transform must not disable the third-person arm animation.
        std::array<float, kVariables.size()> preparedValues{};

        std::size_t prepared = 0;
        for (std::size_t i = 0; i < kVariables.size(); ++i) {
            auto const index = MolangVariable::getVariableIndex(HashedString::computeHash(kVariables[i]));

            auto* variable =
                index == MolangVariableIndex::Unknown
                    ? nullptr
                    : mVariables->_getMolangVariable(index, MolangVariableMap::MissingVariableHandling::NoError);
            if (!variable) {
                if (i < 2) {
                    return;
                }
                continue;
            }

            auto& saved     = mSaved[prepared];
            saved.mVariable = variable;
            saved.mValue.emplace(variable->mValue);

            MolangVariableSettings const&           settings    = variable->mSettings;
            std::unique_ptr<MolangScriptArg> const& publicValue = variable->mPublicValue;
            if (settings.mAccessSpecifier == MolangVariableSetting_AccessSpecifier::Public && publicValue) {
                saved.mPublicTarget = publicValue.get();
                saved.mPublicValue.emplace(*publicValue);
            }

            preparedValues[prepared++] = values[i];
        }
        for (std::size_t i = 0; i < prepared; ++i) {
            ++mCount;
            MolangScriptArg& value = mSaved[i].mVariable->mValue;

            value.mType = MolangScriptArgType::Float;
            value.mPOD  = MolangScriptArgPOD{preparedValues[i]};
            if (auto* publicValue = mSaved[i].mPublicTarget) {
                publicValue->mType = MolangScriptArgType::Float;
                publicValue->mPOD  = MolangScriptArgPOD{preparedValues[i]};
            }
        }
    } catch (...) {
        restore();
    }
}

KineticPoseContext::~KineticPoseContext() {
    restore();
    mCurrent = mPrevious;
}

void KineticPoseContext::restore() {
    while (mCount) {
        auto& saved = mSaved[--mCount];

        std::unique_ptr<MolangScriptArg> const& publicValue = saved.mVariable->mPublicValue;
        if (saved.mPublicValue && publicValue.get() == saved.mPublicTarget) {
            *publicValue = std::move(*saved.mPublicValue);
        }

        saved.mPublicValue.reset();
        saved.mVariable->mValue = std::move(*saved.mValue);
        saved.mValue.reset();
    }
}

} // namespace companion
