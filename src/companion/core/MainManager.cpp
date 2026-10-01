#include "companion/core/MainManager.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/core/Platform.h"
#include "companion/hook/HookManager.h"

namespace companion {

ll::Expected<> MainManager::initModWhileLoading([[maybe_unused]] ll::mod::NativeMod& mod) {
    ComponentRegistry::getInstance().registerBuiltins();

    if (auto res = HookManager::initHooks(); !res) {
        return res;
    }

    if (auto res = initPlatform(); !res) {
        return res;
    }

    return {};
}

ll::Expected<> MainManager::initModWhileEnabling([[maybe_unused]] ll::mod::NativeMod& mod) { return {}; }

ll::Expected<> MainManager::disableMod() { return disablePlatform(); }

} // namespace companion