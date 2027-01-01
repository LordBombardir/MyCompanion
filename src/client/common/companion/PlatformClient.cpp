#include "companion/core/Platform.h"

#include "companion/component/behavior/Profile/ClientProfileCache.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"
#include "companion/patch/Equippable/HeadBlockRenderPatch.h"

namespace companion {

ll::Expected<> initPlatform() {
    if (auto result = enableClientProfiles(); !result) {
        return result;
    }

    if (auto res = applyHeadBlockRenderPatch(); !res) {
        disableClientProfiles();
        return res;
    }

    return {};
}

ll::Expected<> disablePlatform() {
    restoreHeadBlockRenderPatch();

    disableClientProfiles();
    return {};
}

} // namespace companion
