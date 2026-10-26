#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include <ll/api/memory/Hook.h>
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
    ProfileGuiItemHook,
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
    ProfileRenderContext guard(stack, itemRenderSpace(ProfileRenderSpace::Inventory));
    origin(context, type, stack, x, y, light, alpha, scale, frame, allowAnimation, zOrder, customIconUVCoords);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileDroppedItemHook,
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

    ProfileRenderContext guard(actor.mItem.get(), ProfileRenderSpace::Dropped);
    origin(context, data);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileHeadGearHook,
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
    ProfileRenderContext guard(stack, ProfileRenderSpace::Equipped);
    origin(context, metadata, stack, actor, bones);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileHandItemHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::renderItem,
    void,
    BaseActorRenderContext& context,
    Actor&                  actor,
    ItemStack const&        stack,
    bool                    json,
    ItemContextFlags        flags,
    bool                    matrix,
    bool                    mainHand
) {
    ProfileRenderContext guard(stack, itemRenderSpace(ProfileRenderSpace::Hand));
    origin(context, actor, stack, json, flags, matrix, mainHand);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileHandItemNewHook,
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
    ProfileRenderContext guard(stack, itemRenderSpace(ProfileRenderSpace::Hand));
    origin(context, actor, stack, flags, brightness);
}

} // namespace companion
