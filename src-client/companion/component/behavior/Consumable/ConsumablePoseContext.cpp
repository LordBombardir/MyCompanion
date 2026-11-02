#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include "companion/runtime/context/RenderItemContext.h"

#include "companion/component/behavior/Consumable/ConsumableAnimationState.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/entity/components/MobVariableIndexComponent.h>
#include <mc/util/MolangVariable.h>
#include <mc/util/MolangVariableMap.h>
#include <mc/world/actor/RenderParams.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

namespace {
std::optional<std::string_view> equipmentName(SharedTypes::Legacy::UseAnimation animation) {
    using Animation = SharedTypes::Legacy::UseAnimation;
    switch (animation) {
    case Animation::Block:
        return "shield";
    case Animation::Bow:
        return "bow";
    case Animation::Crossbow:
        return "crossbow";
    default:
        return std::nullopt;
    }
}
} // namespace

thread_local ConsumablePoseContext* ConsumablePoseContext::mCurrent = nullptr;

ConsumablePoseContext::ConsumablePoseContext(RenderParams& params)
: mActor(params.mActor),
  mVariables(params.mVariables),
  mPrevious(mCurrent) {
    mCurrent = this;
    if (!mActor || !mVariables || !mActor->isPlayer()) return;

    for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
        if (scope->mActor == mActor && scope->mVariables == mVariables && scope->mCount) {
            mBlocking      = scope->mBlocking;
            mRemaining     = scope->mRemaining;
            mEquipmentName = scope->mEquipmentName;
            return;
        }
    }

    try {
        auto& player = static_cast<Player&>(*mActor);

        auto const state   = ConsumableAnimationState::get(player);
        auto const indices = player.getEntityContext().tryGetComponent<MobVariableIndexComponent>();
        if (!state || !indices) return;

        using Animation = SharedTypes::Legacy::UseAnimation;

        auto const animation = state->mAnimation;

        mBlocking      = animation == Animation::Block;
        mRemaining     = state->mRemaining;
        mEquipmentName = equipmentName(animation);

        set(indices->mIsBlocking, animation == Animation::Block ? 1.0f : 0.0f);
        set(indices->mIsBowAndArrow, animation == Animation::Bow ? 1.0f : 0.0f);
        set(indices->mIsBrandishingSpear, animation == Animation::Spear ? 1.0f : 0.0f);
        set(indices->mIsHoldingSpyglass, animation == Animation::Spyglass ? 1.0f : 0.0f);
        set(indices->mIsTootingGoatHorn, animation == Animation::GoatHorn ? 1.0f : 0.0f);
        set(indices->mIsUsingBrush, animation == Animation::Brush ? 1.0f : 0.0f);

        set(indices->mUseItemStartupProgress, state->startupProgress());
        set(indices->mUseItemIntervalProgress, state->intervalProgress());
        set(indices->mChargeAmount, state->chargeProgress());
        // This resource-defined public input has no MobVariableIndexComponent
        // field. Resolve an existing index; do not create variables in packs
        // which omit the native player controllers.
        set(MolangVariable::getVariableIndex(HashedString::computeHash("variable.item_use_normalized")),
            state->normalizedProgress());
    } catch (...) {
        restore();

        mBlocking.reset();
        mRemaining.reset();
        mEquipmentName.reset();
    }
}

ConsumablePoseContext::~ConsumablePoseContext() {
    restore();
    mCurrent = mPrevious;
}

std::optional<bool> ConsumablePoseContext::blockingOverride(Actor const& actor) noexcept {
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        // An unrelated inner pose for this actor is a barrier, even when it has
        // no active consumable. Do not inherit an older render's query state.
        if (scope->mActor == &actor) return scope->mBlocking;
    }

    return std::nullopt;
}

std::optional<int> ConsumablePoseContext::remainingOverride(Actor const& actor) noexcept {
    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (scope->mActor == &actor) return scope->mRemaining;
    }

    return std::nullopt;
}

std::optional<std::string_view>
ConsumablePoseContext::equipmentNameOverride(Actor const& actor, HandSlot hand, ItemStackBase const* rendered) {
    rendered = RenderItemContext::original(rendered);
    if ((hand != HandSlot::Mainhand && hand != HandSlot::Offhand) || !actor.isPlayer()) return std::nullopt;

    for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
        if (scope->mActor != &actor) continue;
        if (!scope->mEquipmentName) return std::nullopt;

        auto const& player = static_cast<Player const&>(actor);
        // A nested rendered stack may differ from the actor's active item even
        // when both share the same Item definition. Compare the per-stack data.
        auto const state = ConsumableAnimationState::get(player);
        if (!state || equipmentName(state->mAnimation) != scope->mEquipmentName) return std::nullopt;

        // Native shield controllers give offhand priority. The consumable is
        // used in mainhand, so an offhand shield must not select the other arm.
        if (hand == HandSlot::Offhand) {
            if (rendered || state->mAnimation != SharedTypes::Legacy::UseAnimation::Block) return std::nullopt;
            return std::string_view{};
        }

        if (rendered) {
            // Remote poses have no local PlayerItemInUse. The accepted snapshot
            // is already bound to this held stack; local capture validates it too.
            auto const& active = player.getCarriedItem();
            if (rendered->isNull() || !active.matchesItem(*rendered) || !active.hasSameUserData(*rendered))
                return std::nullopt;
        }

        return scope->mEquipmentName;
    }

    return std::nullopt;
}

void ConsumablePoseContext::set(MolangVariableIndex index, float value) {
    if (index == MolangVariableIndex::Unknown || mCount == mSaved.size()) return;

    auto* variable = mVariables->_getMolangVariable(index, MolangVariableMap::MissingVariableHandling::NoError);
    if (!variable) return;

    for (std::size_t i = 0; i < mCount; ++i) {
        if (mSaved[i].mVariable == variable) return;
    }

    MolangScriptArg& arg = variable->mValue;

    auto& saved     = mSaved[mCount];
    saved.mVariable = variable;
    saved.mValue.emplace(arg);

    MolangVariableSettings const& settings = variable->mSettings;

    std::unique_ptr<MolangScriptArg> const& publicValue = variable->mPublicValue;
    if (settings.mAccessSpecifier == MolangVariableSetting_AccessSpecifier::Public && publicValue) {
        saved.mPublicTarget = publicValue.get();
        saved.mPublicValue.emplace(*publicValue);
    }

    ++mCount;

    // Keep a complete value: a custom controller can assign a different type
    // to the same input while evaluating. Its inactive variant is not scratch space.
    arg.mType = MolangScriptArgType::Float;
    arg.mPOD  = MolangScriptArgPOD{value};
    if (saved.mPublicTarget) {
        saved.mPublicTarget->mType = MolangScriptArgType::Float;
        saved.mPublicTarget->mPOD  = MolangScriptArgPOD{value};
    }
}

void ConsumablePoseContext::restore() {
    while (mCount) {
        auto& saved = mSaved[--mCount];

        std::unique_ptr<MolangScriptArg> const& publicValue = saved.mVariable->mPublicValue;
        // The engine owns the cache allocation and may replace it during pose
        // evaluation. Restore only the allocation captured by this scope.
        if (saved.mPublicValue && publicValue.get() == saved.mPublicTarget) {
            *publicValue = std::move(*saved.mPublicValue);
        }

        saved.mPublicValue.reset();

        MolangScriptArg& arg = saved.mVariable->mValue;

        arg = std::move(*saved.mValue);
        saved.mValue.reset();
    }
}

} // namespace companion
