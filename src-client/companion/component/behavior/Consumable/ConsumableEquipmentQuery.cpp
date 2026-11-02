#include "companion/component/behavior/Consumable/ConsumableEquipmentQuery.h"

#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include <mc/deps/core/string/HashedString.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/world/actor/RenderParams.h>

namespace companion {

MolangScriptArg const& ConsumableEquipmentQuery::project(
    RenderParams&                      params,
    std::vector<ExpressionNode> const& arguments,
    MolangScriptArg const&             native
) {
    Actor* actor = params.mActor;
    if (!actor || arguments.size() > 2 || native.mType != MolangScriptArgType::HashType64) return native;

    HandSlot hand = HandSlot::Mainhand;
    if (!arguments.empty()) {
        auto const slot = arguments[0]._getValueIfConstant();
        // Native controller gates use constant slots. Do not re-evaluate an
        // expression after origin: it may assign variables or consume randomness.
        if (!slot) return native;

        if (slot->mType == MolangScriptArgType::Float) {
            if (slot->mPOD.mFloat == 1.0f) hand = HandSlot::Offhand;
            else if (slot->mPOD.mFloat != 0.0f) return native;
        } else if (slot->mType == MolangScriptArgType::HashType64) {
            if (slot->mPOD.mHashType64 == HashedString::computeHash("off_hand")) hand = HandSlot::Offhand;
            else if (slot->mPOD.mHashType64 != HashedString::computeHash("main_hand")) return native;
        } else return native;
    }

    ItemStackBase const* rendered = nullptr;
    if (arguments.size() == 2) {
        auto const flag = arguments[1]._getValueIfConstant();
        if (!flag || flag->mType != MolangScriptArgType::Float) return native;

        float const value = flag->mPOD.mFloat;
        if (value != 0.0f) {
            if (hand != HandSlot::Mainhand) return native;

            rendered = params.mItemStackBasePtr;
            if (!rendered) return native;
        }
    }

    // Preserve maps and all other real offhand names. Only the shield name
    // competes with the mainhand block pose in the native player controller.
    if (hand == HandSlot::Offhand && native.mPOD.mHashType64 != HashedString::computeHash("shield")) return native;

    auto const name = ConsumablePoseContext::equipmentNameOverride(*actor, hand, rendered);
    if (!name) return native;

    MolangScriptArg& result = params.mScratchValue;

    result.mType = MolangScriptArgType::HashType64;
    result.mPOD  = MolangScriptArgPOD{HashedString::computeHash(*name)};
    return result;
}

} // namespace companion
