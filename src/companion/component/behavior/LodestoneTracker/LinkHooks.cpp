#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/types/LodestoneTrackerComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/LodestoneCompassItem.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sLinkTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    LodestoneLinkTrackerHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sLinkTarget),
    bool,
    ItemStack&   stack,
    BlockSource& region,
    BlockPos     position
) {
    bool const hasTracker = sEnabled && !region.getLevel().isClientSide() && LodestoneTrackerBehavior::isCompass(stack)
                         && LodestoneTrackerComponent::get(stack).has_value();
    bool const linked     = origin(stack, region, position);

    if (linked && hasTracker) LodestoneTrackerBehavior::onLinked(stack, region, position);
    return linked;
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for LodestoneCompassItem::linkCompassToLodestone.
constexpr std::array kHooks{SignatureHook::bind<LodestoneLinkTrackerHook>(
    "LodestoneCompassItem::linkCompassToLodestone",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC E8 00 00 00 48 8D AC 24 80 00 00 00 0F 29 75 50 48 C7 45 48 FE FF FF FF 4C 89 C7 48 89 D6 48 89 CB"_sig,
    sLinkTarget
)};
} // namespace

ll::Expected<> registerLodestoneLinkHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterLodestoneLinkHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
