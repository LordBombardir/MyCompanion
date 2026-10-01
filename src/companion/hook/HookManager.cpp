#include "companion/hook/HookManager.h"

#include "companion/hook/GliderHooks.h"

namespace companion {

ll::Expected<> HookManager::initHooks() {
    if (auto res = registerGliderHook(); !res) {
        return res;
    }

    return {};
}

} // namespace companion
