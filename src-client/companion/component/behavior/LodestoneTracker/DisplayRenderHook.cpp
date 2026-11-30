#include "companion/component/behavior/LodestoneTracker/DisplayRenderHook.h"

#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"
#include "companion/interop/DisplayedCompassRenderer.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>
#include <mc/world/item/ItemStack.h>

#include <string>

namespace companion {

namespace {

void* sDisplayRenderTarget = nullptr;
bool  sDisplayHooked       = false;

} // namespace

LL_STATIC_HOOK(
    LodestoneDisplayedCompassHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDisplayRenderTarget),
    void,
    BaseActorRenderContext&                            context,
    dragon::RenderMetadata                             metadata,
    ItemStack const&                                   stack,
    Item const&                                        item,
    ItemBlockActorHelpers::SpriteCalculatorRefs const& calculators,
    BlockSource&                                       region,
    BlockPos const&                                    position,
    std::uint8_t                                       facing,
    Vec3 const&                                        offset,
    float                                              scale,
    bool                                               ignoreLighting,
    std::uint8_t                                       lightEmission,
    float                                              lightMultiplier
) {
    LodestoneDisplayContext const guard(stack, region, position, facing);
    origin(
        context,
        metadata,
        stack,
        item,
        calculators,
        region,
        position,
        facing,
        offset,
        scale,
        ignoreLighting,
        lightEmission,
        lightMultiplier
    );
}

ll::Expected<> registerLodestoneDisplayHook() {
    if (sDisplayHooked) return {};
    using namespace ll::memory_literals;

    // TODO: Request an API for displayed compass rendering with the native stack and region.
    sDisplayRenderTarget =
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 88 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 F0 00 00 00 0F 29 BD E0 00 00 00 0F 29 B5 D0 00 00 00 48 C7 85 C8 00 00 00 FE FF FF FF 4D 89 CD 4D 89 C6"_sig
            .resolve();
    if (!sDisplayRenderTarget) {
        return ll::makeStringError("Displayed compass renderer signature not found");
    }

    int const status = LodestoneDisplayedCompassHook::hook();
    if (status != 0) {
        sDisplayRenderTarget = nullptr;
        return ll::makeStringError("Failed to hook displayed compass renderer: " + std::to_string(status));
    }

    sDisplayHooked = true;
    return {};
}

void unregisterLodestoneDisplayHook() {
    if (sDisplayHooked) {
        LodestoneDisplayedCompassHook::unhook();
        sDisplayHooked = false;
    }

    sDisplayRenderTarget = nullptr;
}

} // namespace companion
