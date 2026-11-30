#include "companion/integration/block/BlockActorDataHooks.h"

#include "companion/component/behavior/Lock/LockPlacementContext.h"
#include "companion/component/behavior/Profile/ProfilePlacementContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/BlockSource.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sPlacementTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

// SkullItem inlines its placement-position calculation. This native callback
// receives the final position and runs before the source item is consumed.
LL_STATIC_HOOK(
    ItemPlaceComponentsBlockDataHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPlacementTarget),
    void,
    Item const&     definition,
    BlockSource&    source,
    ItemStackBase&  item,
    BlockPos const& position
) {
    if (!sEnabled) return origin(definition, source, item, position);
    ProfilePlacementContext const profile(item);
    LockPlacementContext const    locked(item);

    origin(definition, source, item, position);

    profile.finish(source, position);
    locked.finish(source, position);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for Item::updateCustomBlockEntityTag.
constexpr std::array kHooks{SignatureHook::bind<ItemPlaceComponentsBlockDataHook>(
    "Item::updateCustomBlockEntityTag",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC D8 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 40 01 00 00 48 C7 85 38 01 00 00 FE FF FF FF 4C 89 85 30 01 00 00 49 83 78 10 00"_sig,
    sPlacementTarget
)};
} // namespace

ll::Expected<> registerBlockPlacementHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterBlockPlacementHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
