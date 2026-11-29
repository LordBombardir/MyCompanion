#include "companion/component/behavior/ItemModel/ItemModelDroppedContext.h"
#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/renderer/actor/ActorRenderData.h>
#include <mc/client/renderer/actor/DataDrivenRenderer_tempComponent_HumanoidAdditionalRendering.h>
#include <mc/client/renderer/actor/ItemRenderer.h>
#include <mc/client/renderer/game/ItemInHandRenderer.h>
#include <mc/client/renderer/texture/TextureUVCoordinateSet.h>
#include <mc/common/Brightness.h>
#include <mc/deps/minecraft_renderer/framebuilder/dragon/RenderMetadata.h>
#include <mc/world/actor/ActorType.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

namespace {

ProfileRenderSpace itemRenderSpace(ProfileRenderSpace fallback) {
    auto const current = ProfileRenderContext::space();
    return current == ProfileRenderSpace::Dropped || current == ProfileRenderSpace::Hand ? current : fallback;
}

} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsGuiItemHook,
    ll::memory::HookPriority::Normal,
    ItemRenderer,
    &ItemRenderer::renderGuiItemInChunk,
    void,
    BaseActorRenderContext&                      context,
    ItemRenderChunkType                          type,
    ItemStack const&                             stack,
    float                                        x,
    float                                        y,
    float                                        light,
    float                                        alpha,
    float                                        scale,
    int                                          frame,
    bool                                         allowAnimation,
    int                                          zOrder,
    std::optional<TextureUVCoordinateSet> const& customIconUVCoords
) {
    // The Skull block-shape branch calls renderInGui directly, before the
    // _renderGuiEntityBlockItem fallback. Cover both paths with this scope.
    ItemModelProjection const model(stack);

    auto const& visual = model.stack(stack);
    if (model.changed()) {
        type  = InventoryItemRenderer::getRenderTypeFromItem(visual);
        frame = 0;
    }

    ProfileRenderContext guard(visual, itemRenderSpace(ProfileRenderSpace::Inventory));
    origin(
        context,
        type,
        visual,
        x,
        y,
        light,
        alpha,
        scale,
        frame,
        allowAnimation,
        zOrder,
        model.changed() ? std::nullopt : customIconUVCoords
    );
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsDroppedItemHook,
    ll::memory::HookPriority::Normal,
    ItemRenderer,
    &ItemRenderer::$render,
    void,
    BaseActorRenderContext& context,
    ActorRenderData&        data
) {
    // Skulls can bypass _renderBlockItem and go directly to _renderItemGroup.
    // Establish the actor context before either branch enters hand rendering.
    if (!data.mActor || !data.mActor->isType(ActorType::ItemEntity)) {
        origin(context, data);
        return;
    }

    auto const& actor = static_cast<ItemActor const&>(*data.mActor);

    ItemModelDroppedContext const model(actor.mItem.get());

    ProfileRenderContext guard(model.stack(), ProfileRenderSpace::Dropped);
    origin(context, data);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsDroppedItemGroupHook,
    ll::memory::HookPriority::Normal,
    ItemRenderer,
    &ItemRenderer::_renderItemGroup,
    void,
    BaseActorRenderContext& context,
    ItemActor&              actor,
    int                     count,
    float                   scale,
    float                   alpha,
    bool                    useMatrixAsIs
) {
    ItemModelDroppedContext const model(actor.mItem.get());

    ProfileRenderContext const    profile(model.stack(), ProfileRenderSpace::Dropped);
    LodestoneDisplayContext const lodestone(actor, alpha);
    origin(context, actor, count, scale, alpha, useMatrixAsIs);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsHeadGearHook,
    ll::memory::HookPriority::Normal,
    DataDrivenRenderer_tempComponent_HumanoidAdditionalRendering,
    &DataDrivenRenderer_tempComponent_HumanoidAdditionalRendering::_renderHeadGear,
    void,
    BaseActorRenderContext&       context,
    dragon::RenderMetadata const  metadata,
    ItemStack const&              stack,
    Actor*                        actor,
    std::vector<BoneOrientation>* bones
) {
    ItemModelProjection const model(stack);

    auto const& visual = model.stack(stack);

    ProfileRenderContext guard(visual, ProfileRenderSpace::Equipped);
    origin(context, metadata, visual, actor, bones);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsHandItemNewHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::renderItemNew,
    void,
    BaseActorRenderContext& context,
    Actor&                  actor,
    ItemStack const&        stack,
    ItemContextFlags        flags,
    Brightness              brightness
) {
    ItemModelProjection const model(stack);

    auto const& visual = model.stack(stack);

    ProfileRenderContext guard(visual, itemRenderSpace(ProfileRenderSpace::Hand));
    origin(context, actor, visual, flags, brightness);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsGuiItemNewHook,
    ll::memory::HookPriority::Normal,
    ItemRenderer,
    &ItemRenderer::renderGuiItemNew,
    void,
    BaseActorRenderContext& context,
    ItemStack const&        stack,
    int                     frame,
    float                   x,
    float                   y,
    bool                    foil,
    float                   transparency,
    float                   light,
    float                   scale,
    int                     zOrder
) {
    ItemModelProjection const model(stack);

    auto const& visual = model.stack(stack);
    if (model.changed()) frame = 0;

    ProfileRenderContext guard(visual, itemRenderSpace(ProfileRenderSpace::Inventory));
    origin(context, visual, frame, x, y, foil, transparency, light, scale, zOrder);
}

} // namespace companion
