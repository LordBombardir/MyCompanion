#include "companion/core/Platform.h"

#include "companion/patch/Equippable/HeadBlockRenderPatch.h"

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
