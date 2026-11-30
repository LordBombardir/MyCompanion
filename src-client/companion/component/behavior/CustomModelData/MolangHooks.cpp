#include "companion/component/behavior/CustomModelData/CustomModelDataRuntime.h"

#include "companion/Main.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/util/molang/ExpressionQueries.h>

namespace companion {

namespace {
void* sMolangInitializationTarget = nullptr;
} // namespace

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

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for ExpressionNode::_initializeMolangQueries.
constexpr std::array kHooks{SignatureHook::bind<CustomModelDataMolangInitializationHook>(
    "ExpressionNode::_initializeMolangQueries",
    "55 41 57 41 56 41 55 41 54 56 57 53 B8 E8 AF 00 00 E8 ?? ?? ?? ?? 48 29 C4 48 8D AC 24 80 00 00 00"_sig,
    sMolangInitializationTarget
)};
} // namespace

ll::Expected<> registerMolangInitializationHook() { return installSignatureHooks(kHooks); }

void unregisterMolangInitializationHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
