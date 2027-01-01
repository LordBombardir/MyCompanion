#include "companion/component/behavior/CustomModelData/CustomModelDataRuntime.h"

#include "companion/Main.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/util/molang/ExpressionQueries.h>

namespace companion {

static void* sMolangInitializationTarget = nullptr;

LL_STATIC_HOOK(
    CustomModelDataMolangInitializationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sMolangInitializationTarget),
    bool,
    ExpressionQueries&& queries
) {
    bool const result = origin(std::move(queries));
    if (result) {
        if (auto refreshed = onMolangQueriesInitialized(); !refreshed) {
            Main::getInstance().getSelf().getLogger().error(
                "custom_model_data queries: {}",
                refreshed.error().message()
            );
        }
    }

    return result;
}

using ll::memory_literals::operator""_sig;

// TODO: Request MCAPI for ExpressionNode::_initializeMolangQueries.
static constexpr std::array MolangInitializationHooks{SignatureHook::bind<CustomModelDataMolangInitializationHook>(
    "ExpressionNode::_initializeMolangQueries",
    "55 41 57 41 56 41 55 41 54 56 57 53 B8 E8 AF 00 00 E8 ?? ?? ?? ?? 48 29 C4 48 8D AC 24 80 00 00 00"_sig,
    sMolangInitializationTarget
)};

ll::Expected<> registerMolangInitializationHook() { return installSignatureHooks(MolangInitializationHooks); }

void unregisterMolangInitializationHook() {
    if (!removeSignatureHooks(MolangInitializationHooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove Molang initialization hook");
    }
}

} // namespace companion
