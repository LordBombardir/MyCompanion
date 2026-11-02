#include "companion/component/behavior/Dye/SignDyeContext.h"

#include "companion/component/types/DyeComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/core/math/Color.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/block/SignBlock.h>

#include <string>

namespace companion {

LL_AUTO_TYPE_STATIC_HOOK(
    SignDyeInteractionHook,
    ll::memory::HookPriority::Normal,
    SignBlock,
    &SignBlock::_getInteractResult,
    SignBlock::SignInteractionResult,
    SignBlockActor& blockActor,
    SignTextSide    side,
    ItemStack&      item,
    Player&         player,
    BlockPos const& position,
    uchar           face
) {
    SignDyeContext const context(item);
    return origin(blockActor, side, item, player, position, face);
}

LL_AUTO_TYPE_STATIC_HOOK(
    SignDyeTextColorHook,
    ll::memory::HookPriority::Normal,
    SignBlock,
    &SignBlock::getSignTextColorFromDyeItem,
    mce::Color,
    Item const& item
) {
    if (auto color = SignDyeContext::color(&item)) {
        if (auto name = DyeComponent::name(*color)) {
            // Ask the native text-color routine for this dye's color. Black
            // text in particular differs from the firework/mixing palette.
            ItemStack native;

            native.reinit(std::string("minecraft:") + std::string(*name) + "_dye", 1, 0);
            if (!native.isNull() && native.mItem) {
                return origin(*native.mItem.get());
            }
        }
    }

    return origin(item);
}

} // namespace companion
