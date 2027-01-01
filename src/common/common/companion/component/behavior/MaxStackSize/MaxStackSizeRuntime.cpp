#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/behavior/MaxStackSize/NetworkStackCountHook.h"
#include "companion/component/behavior/MaxStackSize/StackRequestRangeHook.h"
#include "companion/component/behavior/MaxStackSize/StackRequestReadGuard.h"
#include "companion/patch/MaxStackSize/TransferActionPatch.h"

namespace companion {

ll::Expected<> enableMaxStackSizeRuntime() {
    if (auto result = applyTransferActionPatch(); !result) return result;

    if (auto result = registerStackRequestRangeHook(); !result) {
        restoreTransferActionPatch();
        return result;
    }

    if (auto result = registerNetworkStackCountHook(); !result) {
        unregisterStackRequestRangeHook();
        restoreTransferActionPatch();
        return result;
    }

    return {};
}

void disableMaxStackSizeRuntime() {
    unregisterNetworkStackCountHook();
    unregisterStackRequestRangeHook();
    restoreTransferActionPatch();
}

} // namespace companion
