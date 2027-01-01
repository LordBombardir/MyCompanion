#pragma once

#include <cstdint>
#include <mc/util/MolangVariableIndex.h>

class MolangVariable;
class MolangVariableMap;
struct MolangScriptArg;

namespace companion {

[[nodiscard]] MolangVariableIndex findMolangVariableIndex(std::uint64_t hash);
[[nodiscard]] MolangVariable*     findMolangVariable(MolangVariableMap& variables, MolangVariableIndex index);
void                              restoreMolangValue(MolangScriptArg& target, MolangScriptArg& saved);

} // namespace companion
