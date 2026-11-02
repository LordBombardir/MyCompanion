#include "companion/component/behavior/CustomModelData/CustomModelDataRuntime.h"

#include "companion/Main.h"

#include <ll/api/memory/Hook.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/util/molang/ExpressionQueries.h>

namespace companion {

LL_AUTO_STATIC_HOOK(
    CustomModelDataMolangInitializationHook,
    ll::memory::HookPriority::Normal,
    &ExpressionNode::_initializeMolangQueries,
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

} // namespace companion
