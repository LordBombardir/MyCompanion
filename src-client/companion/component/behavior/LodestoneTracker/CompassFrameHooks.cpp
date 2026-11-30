#include "companion/component/behavior/LodestoneTracker/LodestoneCompassFrames.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiContext.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/types/LodestoneTrackerComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/legacy/ActorUniqueID.h>
#include <mc/world/item/AbstractCompassItem.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/LodestoneCompassItem.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/dimension/DimensionType.h>

#include <array>
#include <utility>
#include <variant>

namespace companion {

namespace {

void* sDisplayFrameTarget   = nullptr;
void* sLodestoneFrameTarget = nullptr;

std::optional<int> componentFrame(Mob* holder, ItemStack const* item) {
    if (!isLodestoneCompassRuntimeEnabled() || !item || !LodestoneTrackerBehavior::isCompass(*item)) {
        return std::nullopt;
    }
    if (auto frame = LodestoneDisplayContext::frame(*item)) {
        return frame;
    }

    auto const tracker = LodestoneGuiContext::appliesTo(*item) ? LodestoneGuiContext::tracker(*item)
                                                               : LodestoneTrackerComponent::get(*item);
    if (!tracker) return std::nullopt;
    return holder ? lodestoneCompassFrames().frame(*holder, *tracker) : 0;
}

} // namespace

using CompassCalculatorId = std::variant<ActorUniqueID, std::pair<BlockPos, DimensionType>>;

LL_STATIC_HOOK(
    LodestoneDisplayFrameHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDisplayFrameTarget),
    int,
    CompassCalculatorId& calculator,
    ItemStack const&     item,
    Level const&         level,
    BlockPos const&      position,
    DimensionType const& dimension
) {
    // The display renderer asks for this before getRenderCallAtFrame. Avoid
    // consulting its native tracking database when our scoped target owns it.
    if (auto frame = LodestoneDisplayContext::frame(item)) return *frame;
    return origin(calculator, item, level, position, dimension);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    CompassComponentFrameHook,
    ll::memory::HookPriority::Normal,
    AbstractCompassItem,
    &AbstractCompassItem::$getAnimationFrameFor,
    int,
    Mob*             holder,
    bool             asItemEntity,
    ItemStack const* item,
    bool             shouldAnimate
) {
    if (auto frame = componentFrame(holder, item)) return *frame;
    return origin(holder, asItemEntity, item, shouldAnimate);
}

LL_STATIC_HOOK(
    LodestoneCompassComponentFrameHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sLodestoneFrameTarget),
    int,
    LodestoneCompassItem const& compass,
    Mob*                        holder,
    bool                        asItemEntity,
    ItemStack const*            item,
    bool                        shouldAnimate
) {
    if (auto frame = componentFrame(holder, item)) return *frame;
    return origin(compass, holder, asItemEntity, item, shouldAnimate);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the two LodestoneCompassItem frame getters.
constexpr std::array kHooks{
    SignatureHook::bind<LodestoneDisplayFrameHook>(
        "LodestoneCompassItem::getCompassFrame",
        "41 57 41 56 56 57 53 48 83 EC 50 4C 89 CE 49 89 D6 48 89 CF 48 8B 05 ?? ?? ?? ?? 48 31 E0"_sig,
        sDisplayFrameTarget
    ),
    SignatureHook::bind<LodestoneCompassComponentFrameHook>(
        "LodestoneCompassItem::getAnimationFrameFor",
        "56 57 53 48 81 EC 80 00 00 00 0F 29 7C 24 70 0F 29 74 24 60 48 8B 05 ?? ?? ?? ??"_sig,
        sLodestoneFrameTarget
    ),
};
} // namespace

ll::Expected<> registerLodestoneFrameHooks() { return installSignatureHooks(kHooks); }

void unregisterLodestoneFrameHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
