#pragma once

#include <ll/api/Expected.h>
#include <vector>

class ExpressionNode;
class RenderParams;
struct MolangScriptArg;

namespace companion {

class ConsumableEquipmentQuery final {
public:
    [[nodiscard]] static MolangScriptArg const&
    project(RenderParams& params, std::vector<ExpressionNode> const& arguments, MolangScriptArg const& native);
};

[[nodiscard]] ll::Expected<> enableConsumableEquipmentQuery();
void                         disableConsumableEquipmentQuery();

} // namespace companion
