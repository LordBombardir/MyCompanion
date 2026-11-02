#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/renderer/game/ItemInHandRenderer.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemRenderCallComponentsHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::getRenderCallAtFrame,
    ItemRenderCall const&,
    BaseActorRenderContext& context,
    ItemStack const&        item,
    int                     frame
) {
    ItemModelProjection const model(item);

    auto const& visual = model.stack(item);
    if (model.changed()) frame = 0;

    if (auto replacement = LodestoneDisplayContext::frame(visual)) {
        frame = *replacement;
    }

    return origin(context, visual, frame);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemTessellateComponentsHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::tessellateAtFrame,
    void,
    BaseActorRenderContext& context,
    Mob*                    holder,
    ItemStack const&        item,
    int                     frame
) {
    ItemModelProjection const model(item);

    auto const& visual = model.stack(item);
    if (model.changed()) frame = 0;

    if (auto replacement = LodestoneDisplayContext::frame(visual)) {
        frame = *replacement;
    }

    origin(context, holder, visual, frame);
}

} // namespace companion
