#include "companion/component/behavior/Enchantable/EnchantableRuntime.h"

#include "companion/patch/Enchantable/EnchantabilityReadPatch.h"

#include <atomic>

namespace companion {

namespace {
std::atomic_bool sEnabled{false};
}

ll::Expected<> enableEnchantableRuntime() {
    if (sEnabled) return {};
    if (auto result = registerEnchantableSelectionHook(); !result) return result;
    if (auto result = applyEnchantabilityReadPatch(); !result) {
        unregisterEnchantableSelectionHook();
        return result;
    }

    sEnabled = true;
    return {};
}

void disableEnchantableRuntime() {
    sEnabled = false;
    restoreEnchantabilityReadPatch();
    unregisterEnchantableSelectionHook();
}

bool isEnchantableRuntimeEnabled() { return sEnabled; }

} // namespace companion
