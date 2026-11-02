#include "companion/component/behavior/InteractAnimation/InteractItemTransformContext.h"
#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"
#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/KineticWeapon/KineticItemTransformContext.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/renderer/game/ItemInHandRenderer.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    HandItemComponentsHook,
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
    auto const current = ProfileRenderContext::space();
    auto const space   = current == ProfileRenderSpace::Dropped || current == ProfileRenderSpace::Hand
                           ? current
                           : ProfileRenderSpace::Hand;

    ItemModelProjection const model(stack);

    auto const& visual = model.stack(stack);

    ProfileRenderContext const         profile(visual, space);
    InteractItemTransformContext const interaction(context, actor, visual, flags, mainHand);
    KineticItemTransformContext const  kinetic(context, actor, visual, flags, mainHand);

    origin(context, actor, visual, json, flags, matrix, mainHand);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    OffhandItemComponentsHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::renderOffhandItem,
    void,
    BaseActorRenderContext& context,
    Player&                 player,
    ItemContextFlags        flags
) {
    ItemStack const& stack = mOffHandItem;

    ProfileRenderContext const         profile(stack, ProfileRenderSpace::Hand);
    InteractRenderContext const        interaction(&player, stack, HandSlot::Offhand);
    InteractItemTransformContext const transform(context, player, stack, flags, false);

    origin(context, player, flags);
}

} // namespace companion
