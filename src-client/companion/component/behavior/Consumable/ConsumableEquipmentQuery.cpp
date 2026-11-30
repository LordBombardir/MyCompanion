#include "companion/component/behavior/Consumable/ConsumableEquipmentQuery.h"

#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include "companion/interop/NativeMember.h"
#include <ll/api/memory/Signature.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/world/actor/RenderParams.h>

namespace companion {

namespace {
std::optional<MolangScriptArg> readConstant(ExpressionNode const& node) {
    using namespace ll::memory_literals;
    using Read = std::optional<MolangScriptArg> (ExpressionNode::*)() const;
    // TODO: Request MCAPI for ExpressionNode::_getValueIfConstant.
    static auto const read = nativeMember<Read>(
        "55 56 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 48 89 D6 C6 85 80 00 00 00 00"_sig
            .resolve()
    );
    if (!read) return std::nullopt;
    return (node.*read)();
}
} // namespace

MolangScriptArg const& ConsumableEquipmentQuery::project(
    RenderParams&                      params,
    std::vector<ExpressionNode> const& arguments,
    MolangScriptArg const&             native
) {
    Actor* actor = params.mActor;
    if (!actor || arguments.size() > 2 || native.mType != MolangScriptArgType::HashType64) return native;

    HandSlot hand = HandSlot::Mainhand;
    if (!arguments.empty()) {
        auto const slot = readConstant(arguments[0]);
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
        auto const flag = readConstant(arguments[1]);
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
