#include "companion/component/behavior/Consumable/ConsumableRenderContext.h"
#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/client/renderer/game/ItemInHandRenderer.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    FirstPersonComponentsContextHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::renderFirstPerson,
    void,
    BaseActorRenderContext& context,
    Matrix const&           previousProjection,
    ItemContextFlags        flags
) {
    auto const&                   item = mHandAnimationState.get()[HandSlot::Mainhand].mItem.get();
    ConsumableRenderContext const consumption(mClient.getLocalPlayer(), item);
    InteractRenderContext const   interaction(mClient.getLocalPlayer(), item);

    origin(context, previousProjection, flags);
}

} // namespace companion
