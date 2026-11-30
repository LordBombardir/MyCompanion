#include "companion/component/behavior/Dye/DyeRuntime.h"

#include "companion/patch/Dye/DyeReadPatch.h"

#include <atomic>

namespace companion {

namespace {
std::atomic_bool sEnabled{false};
}

ll::Expected<> enableDyeRuntime() {
    if (sEnabled) return {};
    if (auto result = registerLoomDyeHook(); !result) return result;
#ifdef LL_PLAT_C
    if (auto result = registerSignDyeHooks(); !result) {
        unregisterLoomDyeHook();
        return result;
    }
#endif
    if (auto result = applyDyeReadPatch(); !result) {
#ifdef LL_PLAT_C
        unregisterSignDyeHooks();
#endif
        unregisterLoomDyeHook();
        return result;
    }

    sEnabled = true;
    return {};
}

void disableDyeRuntime() {
    sEnabled = false;
    restoreDyeReadPatch();
#ifdef LL_PLAT_C
    unregisterSignDyeHooks();
#endif
    unregisterLoomDyeHook();
}

bool isDyeRuntimeEnabled() { return sEnabled; }

} // namespace companion
