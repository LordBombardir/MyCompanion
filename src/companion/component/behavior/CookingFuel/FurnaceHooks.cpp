#include "companion/component/behavior/CookingFuel/FurnaceCookingContext.h"

#include "companion/patch/CookingFuel/FurnaceBurnDurationPatch.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/actor/FurnaceBlockActor.h>
#include <mc/world/level/block/actor/component/IVanillaTickBlockActorComponent.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sCanBurnTarget = nullptr;
void*            sSaveTarget    = nullptr;
void*            sLoadTarget    = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_AUTO_TYPE_STATIC_HOOK(
    CookingFuelFuelSlotHook,
    ll::memory::HookPriority::Normal,
    FurnaceBlockActor,
    &FurnaceBlockActor::isItemAllowedInFuelSlot,
    bool,
    int                  slot,
    ItemStackBase const& item,
    int                  amount
) {
    if (sEnabled && slot == FurnaceBlockActor::SlotFuel) {
        if (auto const duration = FurnaceCookingContext::burnDuration(item, 200.0f)) return *duration > 0.0f;
    }
    return origin(slot, item, amount);
}

LL_STATIC_HOOK(
    CookingFuelCanBurnHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCanBurnTarget),
    bool,
    FurnaceBlockActor& furnace,
    Recipes const&     recipes
) {
    bool const allowed = origin(furnace, recipes);

    if (sEnabled) FurnaceCookingContext::onCanBurn(furnace, allowed);
    return allowed;
}

// This native override receives the secondary tick interface, not the complete furnace.
// The SDK downcast restores its owning object without a hard-coded pointer adjustment.
LL_AUTO_STATIC_HOOK(
    CookingFuelFurnaceTickHook,
    ll::memory::HookPriority::Normal,
    ll::memory::SymbolView{"?tick@FurnaceBlockActor@@UEAAXAEAVBlockSource@@@Z"},
    void,
    IVanillaTickBlockActorComponent* component,
    BlockSource&                     region
) {
    if (!sEnabled || region.getLevel().isClientSide()) return origin(component, region);
    auto& furnace = static_cast<FurnaceBlockActor&>(component->getBlockActor());

    FurnaceCookingContext context(furnace);
    origin(component, region);
    context.finish();
}

LL_STATIC_HOOK(
    CookingFuelFurnaceSaveHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSaveTarget),
    bool,
    FurnaceBlockActor const& furnace,
    CompoundTag&             tag,
    SaveContext const&       saveContext
) {
    bool const saved = origin(furnace, tag, saveContext);
    if (sEnabled && saved) FurnaceCookingContext::save(furnace, tag);
    return saved;
}

LL_STATIC_HOOK(
    CookingFuelFurnaceLoadHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sLoadTarget),
    void,
    FurnaceBlockActor& furnace,
    ILevel&            level,
    CompoundTag const& tag,
    DataLoadHelper&    helper
) {
    origin(furnace, level, tag, helper);
    if (sEnabled) FurnaceCookingContext::load(furnace, tag);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for FurnaceBlockActor::canBurn, save and load.
constexpr std::array kHooks{
    SignatureHook::bind<CookingFuelCanBurnHook>(
        "FurnaceBlockActor::canBurn",
        "55 41 57 41 56 41 54 56 57 53 48 81 EC E0 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 58 01 00 00 FE FF FF FF 48 89 D3"_sig,
        sCanBurnTarget
    ),
    SignatureHook::bind<CookingFuelFurnaceSaveHook>(
        "FurnaceBlockActor::save",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 28 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 A0 00 00 00 FE FF FF FF 4C 89 C7 49 89 CE"_sig,
        sSaveTarget
    ),
    SignatureHook::bind<CookingFuelFurnaceLoadHook>(
        "FurnaceBlockActor::load",
#ifdef LL_PLAT_C
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC C8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 40 FE FF FF FF 4C 89 C7 48 89 CE E8 82 41 01 00"_sig,
#else
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC C8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 40 FE FF FF FF 4C 89 C7 48 89 CE E8 52 38 43 FE"_sig,
#endif
        sLoadTarget
    ),
};
} // namespace

ll::Expected<> enableCookingFuelRuntime() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    if (auto result = applyFurnaceBurnDurationPatch(); !result) {
        (void)removeSignatureHooks(kHooks);
        return result;
    }
    sEnabled = true;
    return {};
}

void disableCookingFuelRuntime() {
    sEnabled = false;
    restoreFurnaceBurnDurationPatch();
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
