#include "companion/interop/NativeMolang.h"

#include <ll/api/memory/Signature.h>
#include <mc/util/MolangScriptArg.h>
#include <mc/util/MolangVariable.h>
#include <mc/util/MolangVariableMap.h>
#include <utility>

namespace companion {

MolangVariableIndex findMolangVariableIndex(std::uint64_t hash) { return MolangVariable::getVariableIndex(hash); }

MolangVariable* findMolangVariable(MolangVariableMap& variables, MolangVariableIndex index) {
    using namespace ll::memory_literals;
    using ErrorHandling = MolangVariableMap::MissingVariableHandling;
    using Find          = MolangVariable* (*)(MolangVariableMap&, MolangVariableIndex, ErrorHandling);
    // TODO: Request MCAPI for MolangVariableMap::_getMolangVariable.
    static auto const find = reinterpret_cast<Find>(
        "56 57 53 48 83 EC 30 0F B7 FA 48 8B 01 4C 8B 49 08 49 29 C1 49 D1 F9 49 39 F9 76 ??"_sig.resolve()
    );
    if (!find || index == MolangVariableIndex::Unknown) return nullptr;
    return find(variables, index, ErrorHandling::NoError);
}

void restoreMolangValue(MolangScriptArg& target, MolangScriptArg& saved) { target = std::move(saved); }

} // namespace companion
