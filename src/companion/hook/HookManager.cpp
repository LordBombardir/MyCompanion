#include "companion/hook/HookManager.h"

#include "companion/hook/GliderHooks.h"
#include "companion/hook/HeadBlockRenderHook.h"

namespace companion {

ll::Expected<> HookManager::initHooks() {
    if (auto res = registerGliderHook(); !res) {
        return res;
    }

    if (auto res = applyHeadBlockRenderPatch(); !res) {
        return res;
    }

    return {};
}

} // namespace companion
