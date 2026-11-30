#include "companion/component/behavior/InteractAnimation/InteractItemTransformContext.h"
#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"
#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/KineticWeapon/KineticItemTransformContext.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/renderer/game/ItemInHandRenderer.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

#include <optional>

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

    std::optional<InteractRenderContext> offhand;
    if (!mainHand && actor.isPlayer()
        && (static_cast<unsigned>(flags) & static_cast<unsigned>(ItemContextFlags::FirstPersonPass)) != 0) {
        offhand.emplace(static_cast<Player*>(&actor), stack, HandSlot::Offhand);
    }

    ProfileRenderContext const         profile(visual, space);
    InteractItemTransformContext const interaction(context, actor, visual, flags, mainHand);
    KineticItemTransformContext const  kinetic(context, actor, visual, flags, mainHand);

    origin(context, actor, visual, json, flags, matrix, mainHand);
}

} // namespace companion
