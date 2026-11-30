#include "companion/integration/render/DisplayedItemHooks.h"

#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"
#include "companion/interop/DisplayedItemRenderer.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#include <string>

namespace companion {
namespace {

void* sDisplayedItemTarget = nullptr;
bool  sDisplayedItemHooked = false;

} // namespace

LL_STATIC_HOOK(
    DisplayedItemComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDisplayedItemTarget),
    void,
    interop::DisplayedItemRenderInput const&           input,
    ItemBlockActorHelpers::SpriteCalculatorRefs const& calculators,
    int                                                facing,
    interop::DisplayedItemRenderState&                 state,
    float                                              rotation,
    bool                                               shelf
) {
    ItemModelProjection const model(input.mItem);

    auto const& visual = model.stack(input.mItem);

    ProfileRenderContext const profile(visual, ProfileRenderSpace::Displayed);
    if (!model.changed()) {
        origin(input, calculators, facing, state, rotation, shelf);
        return;
    }

    // Choose the native model before its block/special-item branch, not just
    // when it eventually asks for an icon. The BlockActor's stack is untouched.
    interop::DisplayedItemRenderInput projected{
        input.mContext,
        input.mRegion,
        input.mPosition,
        visual,
        input.mDisplayEntity,
        input.mRenderId,
        input.mFrameAlpha,
        input.mRenderType,
        input.mIgnoreLighting,
    };

    RenderItemContext const source(input.mItem, projected.mItem);
    origin(projected, calculators, facing, state, rotation, shelf);
}

ll::Expected<> registerDisplayedItemHooks() {
    if (sDisplayedItemHooked) return {};
    using namespace ll::memory_literals;

    // TODO: Request an API for the renderer shared by item frames and shelves.
    sDisplayedItemTarget =
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 58 05 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 C0 04 00 00 0F 29 BD B0 04 00 00 0F 29 B5 A0 04 00 00 48 C7 85 98 04 00 00 FE FF FF FF 4C 89 CF 45 89 C7 49 89 D6 48 89 CE"_sig
            .resolve();

    if (!sDisplayedItemTarget) {
        return ll::makeStringError("Shared displayed-item renderer signature not found");
    }

    int const status = DisplayedItemComponentsHook::hook();
    if (status != 0) {
        sDisplayedItemTarget = nullptr;
        return ll::makeStringError("Failed to hook shared displayed-item renderer: " + std::to_string(status));
    }

    sDisplayedItemHooked = true;
    return {};
}

void unregisterDisplayedItemHooks() {
    if (sDisplayedItemHooked) {
        DisplayedItemComponentsHook::unhook();
        sDisplayedItemHooked = false;
    }

    sDisplayedItemTarget = nullptr;
}

} // namespace companion
