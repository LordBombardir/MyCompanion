#include "companion/component/behavior/CookingFuel/FurnaceCookingContext.h"

#include "companion/patch/CookingFuel/FurnaceBurnDurationPatch.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/actor/FurnaceBlockActor.h>
#include <mc/world/level/block/actor/component/IVanillaTickBlockActorComponent.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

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

LL_AUTO_TYPE_INSTANCE_HOOK(
    CookingFuelCanBurnHook,
    ll::memory::HookPriority::Normal,
    FurnaceBlockActor,
    &FurnaceBlockActor::canBurn,
    bool,
    Recipes const& recipes
) {
    bool const allowed = origin(recipes);

    if (sEnabled) FurnaceCookingContext::onCanBurn(*this, allowed);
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

LL_AUTO_TYPE_INSTANCE_HOOK(
    CookingFuelFurnaceSaveHook,
    ll::memory::HookPriority::Normal,
    FurnaceBlockActor,
    &FurnaceBlockActor::$save,
    bool,
    CompoundTag&       tag,
    SaveContext const& saveContext
) {
    bool const saved = origin(tag, saveContext);
    if (sEnabled && saved) FurnaceCookingContext::save(*this, tag);
    return saved;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    CookingFuelFurnaceLoadHook,
    ll::memory::HookPriority::Normal,
    FurnaceBlockActor,
    &FurnaceBlockActor::$load,
    void,
    ILevel&            level,
    CompoundTag const& tag,
    DataLoadHelper&    helper
) {
    origin(level, tag, helper);
    if (sEnabled) FurnaceCookingContext::load(*this, tag);
}

ll::Expected<> enableCookingFuelRuntime() {
    if (sEnabled) return {};
    if (auto result = applyFurnaceBurnDurationPatch(); !result) {
        return result;
    }
    sEnabled = true;
    return {};
}

void disableCookingFuelRuntime() {
    sEnabled = false;
    restoreFurnaceBurnDurationPatch();
}

} // namespace companion
