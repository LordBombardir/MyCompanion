#include "companion/runtime/RuntimeManager.h"
#include "companion/component/behavior/Glider/GliderHooks.h"
#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"

#include <array>
#include <cstddef>

namespace companion {

namespace {

struct RuntimeModule {
    ll::Expected<> (*mEnable)();
    void (*mDisable)();
};

// Exported hooks use LL_AUTO_* registration; only signature hooks and patches need this lifecycle.
constexpr std::array kModules = {
    RuntimeModule{registerGliderHook,        unregisterGliderHook      },
    RuntimeModule{enableMaxStackSizeRuntime, disableMaxStackSizeRuntime},
};
std::size_t sEnabledModules = 0;

} // namespace

ll::Expected<> RuntimeManager::init() {
    while (sEnabledModules < kModules.size()) {
        auto result = kModules[sEnabledModules].mEnable();
        if (!result) {
            disable();
            return result;
        }

        ++sEnabledModules;
    }

    return {};
}

ll::Expected<> RuntimeManager::disable() {
    while (sEnabledModules > 0) {
        kModules[--sEnabledModules].mDisable();
    }

    return {};
}

} // namespace companion
