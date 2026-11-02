#include "companion/component/behavior/CookingFuel/FurnaceCookingContext.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/actor/FurnaceBlockActor.h>
#include <mc/world/level/block/actor/component/IVanillaTickBlockActorComponent.h>

namespace companion {

LL_AUTO_TYPE_STATIC_HOOK(
    CookingFuelBurnDurationHook,
    ll::memory::HookPriority::Normal,
    FurnaceBlockActor,
    &FurnaceBlockActor::getBurnDuration,
    float,
    ItemStackBase const& item,
    float                interval
) {
    auto result = FurnaceCookingContext::burnDuration(item, interval);

    float const duration = result ? *result : origin(item, interval);
    FurnaceCookingContext::onFuelConsumed(item, interval, duration);
    return duration;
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

    FurnaceCookingContext::onCanBurn(*this, allowed);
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
    if (region.getLevel().isClientSide()) return origin(component, region);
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
    if (saved) FurnaceCookingContext::save(*this, tag);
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
    FurnaceCookingContext::load(*this, tag);
}

} // namespace companion
