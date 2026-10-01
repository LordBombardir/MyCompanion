#include "companion/core/Platform.h"

#include "companion/hook/HeadBlockRenderHook.h"

namespace companion {

ll::Expected<> initPlatform() {
    if (auto res = applyHeadBlockRenderPatch(); !res) {
        return res;
    }

    return {};
}

ll::Expected<> disablePlatform() {
    restoreHeadBlockRenderPatch();
    return {};
}

} // namespace companion
