#pragma once

// Client 26.51.1: std::function's stateless equipment-name query invoker receives
// an opaque callable object, RenderParams&, and vector<ExpressionNode> const&.
// It returns MolangScriptArg const& directly (no hidden structure-return pointer).
namespace companion::interop {
struct MolangEquipmentQueryClosure;
}
