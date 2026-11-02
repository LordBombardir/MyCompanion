#include "companion/component/behavior/Dye/DyeRuntime.h"

#include "companion/patch/Dye/DyeReadPatch.h"

#include <atomic>

namespace companion {

namespace {
std::atomic_bool sEnabled{false};
}

ll::Expected<> enableDyeRuntime() {
    if (sEnabled) return {};
    if (auto result = applyDyeReadPatch(); !result) return result;

    sEnabled = true;
    return {};
}

void disableDyeRuntime() {
    sEnabled = false;
    restoreDyeReadPatch();
}

bool isDyeRuntimeEnabled() { return sEnabled; }

} // namespace companion
