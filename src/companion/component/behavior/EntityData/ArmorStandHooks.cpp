#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/ArmorStandItem.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/BlockPos.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sUseTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    ArmorStandEntityDataUseHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sUseTarget),
    InteractionResult*,
    ArmorStandItem const& stand,
    InteractionResult*    storage,
    ItemStack&            item,
    Actor&                actor,
    BlockPos              position,
    uchar                 face,
    HandSlot              handSlot,
    Vec3 const&           hit
) {
    if (!sEnabled) return origin(stand, storage, item, actor, position, face, handSlot, hit);
    // Native placement can call Item::_useOn directly, bypassing ItemStack::useOn.
    // Retain the component before placement consumes the last item in the stack.
    EntityDataSpawnContext context(
        item,
        &actor,
        actor.isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    auto* result = origin(stand, storage, item, actor, position, face, handSlot, hit);

    context.finish();
    return result;
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for ArmorStandItem::_useOn.
constexpr std::array kHooks{SignatureHook::bind<ArmorStandEntityDataUseHook>(
    "ArmorStandItem::_useOn",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC E8 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 50 01 00 00 0F 29 BD 40 01 00 00 0F 29 B5 30 01 00 00 48 C7 85 28 01 00 00 FE FF FF FF 48 89 D6"_sig,
    sUseTarget
)};
} // namespace

ll::Expected<> registerArmorStandPlacementHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterArmorStandPlacementHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
