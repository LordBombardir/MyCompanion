#include "companion/core/MainManager.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/core/Platform.h"
#include "companion/runtime/RuntimeManager.h"

namespace companion {

ll::Expected<> MainManager::initModWhileLoading([[maybe_unused]] ll::mod::NativeMod& mod) {
    ComponentRegistry::getInstance().registerBuiltins();
    return {};
}

ll::Expected<> MainManager::initModWhileEnabling([[maybe_unused]] ll::mod::NativeMod& mod) {
    if (auto res = RuntimeManager::init(); !res) {
        return res;
    }

    if (auto res = initPlatform(); !res) {
        RuntimeManager::disable();
        return res;
    }

    return {};
}

ll::Expected<> MainManager::disableMod() {
    auto platformRes = disablePlatform();

    auto runtimeRes = RuntimeManager::disable();
    if (!runtimeRes) {
        return runtimeRes;
    }

    return platformRes;
}

} // namespace companion
