#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/component/types/EntityDataComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ActorPlacerItem.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>
#include <memory>

namespace companion {
namespace {
void*            sIdentifierTarget       = nullptr;
void*            sRegionIdentifierTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    SpawnEggEntityDataIdentifierHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sIdentifierTarget),
    ActorDefinitionIdentifier*,
    ActorPlacerItem const&     item,
    ActorDefinitionIdentifier* storage,
    ItemStack const&           stack
) {
    if (sEnabled) {
        if (auto const data = EntityDataComponent::get(stack)) return std::construct_at(storage, data->mId);
    }
    return origin(item, storage, stack);
}

LL_STATIC_HOOK(
    SpawnEggEntityDataRegionIdentifierHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sRegionIdentifierTarget),
    ActorDefinitionIdentifier*,
    ActorPlacerItem const&     item,
    ActorDefinitionIdentifier* storage,
    BlockSource&               region
) {
    if (sEnabled) {
        if (auto const id = EntityDataSpawnContext::spawnEggId(item)) return std::construct_at(storage, *id);
    }
    return origin(item, storage, region);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for ActorPlacerItem::getActorIdentifier and _getActorID.
constexpr std::array kHooks{
    SignatureHook::bind<SpawnEggEntityDataIdentifierHook>(
        "ActorPlacerItem::getActorIdentifier",
        "56 48 83 EC 20 48 89 D6 48 8D 91 18 02 00 00 48 89 F1 E8 ?? ?? ?? ?? 48 89 F0"_sig,
        sIdentifierTarget
    ),
    SignatureHook::bind<SpawnEggEntityDataRegionIdentifierHook>(
        "ActorPlacerItem::_getActorID",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 88 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 00 FE FF FF FF 49 89 D5 48 89 CB"_sig,
        sRegionIdentifierTarget
    ),
};
} // namespace

ll::Expected<> registerSpawnEggHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterSpawnEggHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
