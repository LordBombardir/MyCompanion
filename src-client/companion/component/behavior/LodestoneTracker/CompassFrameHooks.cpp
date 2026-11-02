#include "companion/component/behavior/LodestoneTracker/LodestoneCompassFrames.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiContext.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/types/LodestoneTrackerComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/legacy/ActorUniqueID.h>
#include <mc/world/item/AbstractCompassItem.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/LodestoneCompassItem.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/dimension/DimensionType.h>

#include <utility>
#include <variant>

namespace companion {

namespace {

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

LL_AUTO_TYPE_STATIC_HOOK(
    LodestoneDisplayFrameHook,
    ll::memory::HookPriority::Normal,
    LodestoneCompassItem,
    &LodestoneCompassItem::getCompassFrame,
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

LL_AUTO_TYPE_INSTANCE_HOOK(
    LodestoneCompassComponentFrameHook,
    ll::memory::HookPriority::Normal,
    LodestoneCompassItem,
    &LodestoneCompassItem::$getAnimationFrameFor,
    int,
    Mob*             holder,
    bool             asItemEntity,
    ItemStack const* item,
    bool             shouldAnimate
) {
    if (auto frame = componentFrame(holder, item)) return *frame;
    return origin(holder, asItemEntity, item, shouldAnimate);
}

} // namespace companion
