#include "companion/component/behavior/Dye/DyeRuntime.h"
#include "companion/component/behavior/Dye/SignDyeContext.h"

#include "companion/component/types/DyeComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/core/math/Color.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/block/SignBlock.h>

#include <array>
#include <string>

namespace companion {

namespace {
void* sSignInteractionTarget = nullptr;
void* sSignColorTarget       = nullptr;
} // namespace

LL_STATIC_HOOK(
    SignDyeInteractionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSignInteractionTarget),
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

LL_STATIC_HOOK(
    SignDyeTextColorHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSignColorTarget),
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

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for SignBlock::_getInteractResult and getSignTextColorFromDyeItem.
constexpr std::array kHooks{
    SignatureHook::bind<SignDyeInteractionHook>(
        "SignBlock::_getInteractResult",
        "41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC F8 00 00 00 4D 89 CF 44 89 44 24 34 48 89 D6"_sig,
        sSignInteractionTarget
    ),
    SignatureHook::bind<SignDyeTextColorHook>(
        "SignBlock::getSignTextColorFromDyeItem",
        "56 48 83 EC 20 48 89 CE 48 8B 02 48 8B 80 88 00 00 00 48 89 D1 FF 15 ?? ?? ?? ?? 84 C0 74 ??"_sig,
        sSignColorTarget
    ),
};
} // namespace

ll::Expected<> registerSignDyeHooks() { return installSignatureHooks(kHooks); }

void unregisterSignDyeHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
