#include "companion/component/behavior/Profile/DisplayRenderHook.h"

#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>
#include <mc/deps/minecraft_renderer/framebuilder/dragon/RenderMetadata.h>
#include <mc/world/item/ItemStack.h>

#include <cstdint>

class BaseActorRenderContext;
class BlockPos;
class BlockSource;
class Vec3;

namespace companion {

namespace {

void* sDisplayRenderTarget = nullptr;
bool  sDisplayRenderHooked = false;

} // namespace

// Client 26.51.1, RVA 0x559B5D0: the shared displayed-item renderer calls
// this helper for skulls in both item frames and shelves. RenderMetadata is
// passed by value; the remaining references and lighting arguments are forwarded.
// lightEmission is a direct byte at [entry rsp + 0x48] (caller: movb at
// 0x5598005), not SDK Brightness, whose nontrivial copy requires an address.
LL_STATIC_HOOK(
    ProfileDisplayedSkullHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDisplayRenderTarget),
    void,
    BaseActorRenderContext& context,
    dragon::RenderMetadata  metadata,
    ItemStack const&        stack,
    BlockPos const&         position,
    Vec3 const&             offset,
    float                   scale,
    BlockSource&            region,
    bool                    ignoreLighting,
    std::uint8_t            lightEmission,
    float                   lightMultiplier
) {
    ProfileRenderContext guard(stack, ProfileRenderSpace::Displayed);

    origin(context, metadata, stack, position, offset, scale, region, ignoreLighting, lightEmission, lightMultiplier);
}

ll::Expected<> registerProfileDisplayRenderHook() {
    if (sDisplayRenderHooked) {
        return {};
    }

    using namespace ll::memory_literals;
    sDisplayRenderTarget =
        "55 41 57 41 56 41 54 56 57 53 48 81 EC 10 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 8D 80 00 00 00 44 0F 29 45 70 0F 29 7D 60 0F 29 75 50 48 C7 45 48 FE FF FF FF 4C 89 CB 4C 89 C7"_sig
            .resolve();
    if (!sDisplayRenderTarget) {
        return ll::makeStringError("Displayed skull renderer signature not found");
    }

    int const status = ProfileDisplayedSkullHook::hook();
    if (status != 0) {
        sDisplayRenderTarget = nullptr;
        return ll::makeStringError(fmt::format("Failed to hook displayed skull renderer: {}", status));
    }

    sDisplayRenderHooked = true;
    return {};
}

void unregisterProfileDisplayRenderHook() {
    if (sDisplayRenderHooked) {
        ProfileDisplayedSkullHook::unhook();
        sDisplayRenderHooked = false;
    }

    sDisplayRenderTarget = nullptr;
}

} // namespace companion
