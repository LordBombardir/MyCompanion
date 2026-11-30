#include "companion/interop/NativeMolang.h"

#include <ll/api/memory/Signature.h>
#include <mc/util/MolangScriptArg.h>
#include <mc/util/MolangVariableMap.h>

namespace companion {
namespace {

using namespace ll::memory_literals;
using MoveValue = MolangScriptArg& (*)(MolangScriptArg&, MolangScriptArg&&);

MoveValue moveValue() {
    // TODO: Request MCAPI for MolangScriptArg's move assignment.
    static auto const move = reinterpret_cast<MoveValue>(
        "56 48 83 EC 30 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 28 48 39 D1 74 ?? 49 89 D0"_sig.resolve()
    );
    return move;
}

} // namespace

MolangVariableIndex findMolangVariableIndex(std::uint64_t hash) {
    using Find = MolangVariableIndex (*)(std::uint64_t);
    // TODO: Request MCAPI for MolangVariable::getVariableIndex.
    static auto const find = reinterpret_cast<Find>(
        "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 28 48 89 CB 89 DD C1 ED 10 89 DF C1 EF 18"_sig.resolve()
    );
    return find ? find(hash) : MolangVariableIndex::Unknown;
}

MolangVariable* findMolangVariable(MolangVariableMap& variables, MolangVariableIndex index) {
    using ErrorHandling = MolangVariableMap::MissingVariableHandling;
    using Find          = MolangVariable* (*)(MolangVariableMap&, MolangVariableIndex, ErrorHandling);
    // TODO: Request MCAPI for MolangVariableMap::_getMolangVariable.
    static auto const find = reinterpret_cast<Find>(
        "56 57 53 48 83 EC 30 0F B7 FA 48 8B 01 4C 8B 49 08 49 29 C1 49 D1 F9 49 39 F9 76 ??"_sig.resolve()
    );
    if (!find || !moveValue() || index == MolangVariableIndex::Unknown) return nullptr;
    return find(variables, index, ErrorHandling::NoError);
}

void restoreMolangValue(MolangScriptArg& target, MolangScriptArg& saved) {
    // Every saved value comes from findMolangVariable, which checks this binding first.
    moveValue()(target, std::move(saved));
}

} // namespace companion
