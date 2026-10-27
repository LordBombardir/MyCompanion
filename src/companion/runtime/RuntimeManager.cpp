#include "companion/runtime/RuntimeManager.h"

#include "companion/component/behavior/Glider/GliderHooks.h"
#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"

#ifdef LL_PLAT_C
#include "companion/component/behavior/Profile/DisplayRenderHook.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"
#endif

#include <array>
#include <cstddef>

namespace companion {

namespace {

struct RuntimeModule {
    ll::Expected<> (*mEnable)();
    void (*mDisable)();
};

// Exported hooks use LL_AUTO_* registration. Stateful services, signature hooks
// and patches have an explicit lifecycle with rollback in reverse order.
constexpr std::array kModules = {
    RuntimeModule{enableProfileRuntime,             disableProfileRuntime             },
#ifdef LL_PLAT_C
    RuntimeModule{registerProfileDisplayRenderHook, unregisterProfileDisplayRenderHook},
    RuntimeModule{enableTooltipRuntime,             disableTooltipRuntime             },
#endif
    RuntimeModule{registerGliderHook,               unregisterGliderHook              },
    RuntimeModule{enableMaxStackSizeRuntime,        disableMaxStackSizeRuntime        },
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
