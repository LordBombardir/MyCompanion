#include "companion/hook/HookManager.h"

#include "companion/hook/ContainerHooks.h"
#include "companion/hook/GliderHooks.h"

namespace companion {

ll::Expected<> HookManager::initHooks() {
    if (auto res = registerGliderHook(); !res) {
        return res;
    }

    if (auto res = applyTransferActionPatch(); !res) {
        return res;
    }

    if (auto res = registerStackRequestRangeHook(); !res) {
        restoreTransferActionPatch();
        return res;
    }

    if (auto res = registerNetworkStackCountHook(); !res) {
        unregisterStackRequestRangeHook();
        restoreTransferActionPatch();
        return res;
    }

    return {};
}

ll::Expected<> HookManager::disableHooks() {
    unregisterNetworkStackCountHook();
    unregisterStackRequestRangeHook();
    restoreTransferActionPatch();
    return {};
}

} // namespace companion
