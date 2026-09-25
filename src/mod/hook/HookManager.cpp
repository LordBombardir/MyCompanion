#include "mod/hook/HookManager.h"

#include "mod/hook/GliderHooks.h"
#include "mod/hook/HeadBlockRenderHook.h"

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
