#include "companion/component/behavior/Dye/DyeRuntime.h"

#include "companion/patch/Dye/DyeReadPatch.h"

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

ll::Expected<> enableDyeRuntime() {
    if (sEnabled) return {};
#ifdef LL_PLAT_C
    if (auto result = registerSignDyeHooks(); !result) return result;
#endif
    if (auto result = applyDyeReadPatch(); !result) {
#ifdef LL_PLAT_C
        unregisterSignDyeHooks();
#endif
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
}

bool isDyeRuntimeEnabled() { return sEnabled; }

} // namespace companion
