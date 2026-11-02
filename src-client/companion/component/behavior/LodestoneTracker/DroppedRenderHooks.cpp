#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/renderer/actor/ItemRenderer.h>
#include <mc/world/actor/item/ItemActor.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    LodestoneDroppedCompassHook,
    ll::memory::HookPriority::Normal,
    ItemRenderer,
    &ItemRenderer::_renderItemGroup,
    void,
    BaseActorRenderContext& context,
    ItemActor&              actor,
    int                     itemCount,
    float                   scale,
    float                   frameAlpha,
    bool                    useMatrixAsIs
) {
    // ItemRenderer passes this ItemActor through to hand rendering, which
    // otherwise queries compass frames with a null Mob. Keep the real owner.
    LodestoneDisplayContext const guard(actor, frameAlpha);
    origin(context, actor, itemCount, scale, frameAlpha, useMatrixAsIs);
}

} // namespace companion
