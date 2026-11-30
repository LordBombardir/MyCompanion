#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"
#include "companion/component/behavior/Consumable/ConsumablePickupContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/ShareableComponent.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/ai/goal/PickupItemsGoal.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

void*            sRuleTarget      = nullptr;
void*            sPickupTarget    = nullptr;
void*            sCountTarget     = nullptr;
void*            sSlotTarget      = nullptr;
void*            sInventoryTarget = nullptr;
void*            sWantTarget      = nullptr;
void*            sSurplusTarget   = nullptr;
std::atomic_bool sEnabled{false};

template <class Call>
decltype(auto) withPickupContext(Actor const& actor, Call&& native) {
    if (!sEnabled) return native();
    ConsumablePickupContext const context(actor);
    return native();
}

} // namespace

// Win64 member return ABI: the caller owns descriptor storage in RDX.
LL_AUTO_STATIC_HOOK(
    FoxPickupStackDescriptorHook,
    ll::memory::HookPriority::Normal,
    ll::memory::SymbolView{"?getDescriptor@ItemStackBase@@QEBA?AVItemDescriptor@@XZ"},
    ItemDescriptor*,
    ItemStackBase const& stack,
    ItemDescriptor*      storage
) {
    bool const customFood = ConsumablePickupContext::isCustomFood(stack);
    auto*      descriptor = origin(stack, storage);

    ConsumablePickupContext::record(*descriptor, customFood);
    return descriptor;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupDescriptorMatchHook,
    ll::memory::HookPriority::Normal,
    ItemDescriptor,
    static_cast<bool (ItemDescriptor::*)(ItemDescriptor const&, bool) const>(&ItemDescriptor::sameItem),
    bool,
    ItemDescriptor const& candidate,
    bool                  compareAux
) {
    bool const customFood = ConsumablePickupContext::matchesFood(*this, candidate);
    return origin(candidate, compareAux) || customFood;
}

LL_STATIC_HOOK(
    FoxPickupShareableRuleHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sRuleTarget),
    SharedTypes::v1_26_60::ShareableComponentDefinition::ShareableData const*,
    PickupItemsGoal const& goal,
    ItemStack const&       item
) {
    return withPickupContext(goal.mMob, [&] { return origin(goal, item); });
}

LL_STATIC_HOOK(
    FoxPickupPermissionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPickupTarget),
    bool,
    ShareableComponent const& component,
    Actor const&              owner,
    ItemStack const&          item,
    bool                      canPickupAnyItem,
    bool                      canPickupToHandOrEquipment
) {
    return withPickupContext(owner, [&] {
        return origin(component, owner, item, canPickupAnyItem, canPickupToHandOrEquipment);
    });
}

LL_STATIC_HOOK(
    FoxPickupCountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCountTarget),
    int,
    ShareableComponent const& component,
    Actor const&              owner,
    ItemStack const&          item
) {
    return withPickupContext(owner, [&] { return origin(component, owner, item); });
}

LL_STATIC_HOOK(
    FoxPickupSlotHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSlotTarget),
    int,
    ShareableComponent const& component,
    Actor const&              owner,
    ItemActor const&          item
) {
    return withPickupContext(owner, [&] { return origin(component, owner, item); });
}

LL_STATIC_HOOK(
    FoxPickupInventoryHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sInventoryTarget),
    bool,
    ShareableComponent const& component,
    Actor const&              owner,
    ItemStack const&          item,
    bool                      canPickupToHandOrEquipment
) {
    return withPickupContext(owner, [&] { return origin(component, owner, item, canPickupToHandOrEquipment); });
}

LL_STATIC_HOOK(
    FoxPickupWantHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sWantTarget),
    int,
    ShareableComponent const& component,
    Actor const&              owner,
    ItemStack const&          item
) {
    return withPickupContext(owner, [&] { return origin(component, owner, item); });
}

LL_STATIC_HOOK(
    FoxPickupSurplusHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSurplusTarget),
    int,
    ShareableComponent const& component,
    Actor const&              owner,
    ItemStack const&          item,
    ItemStack&                result,
    bool                      includeStackSize
) {
    return withPickupContext(owner, [&] { return origin(component, owner, item, result, includeStackSize); });
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the PickupItemsGoal and ShareableComponent entry points below.
constexpr std::array kHooks{
    SignatureHook::bind<FoxPickupShareableRuleHook>(
        "PickupItemsGoal::_getShareableItem",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 98 00 00 00 48 8D AC 24 80 00 00 00 0F 29 75 00 48 C7 45 F8 FE FF FF FF 48 89 D6 48 8B 81 60 01 00 00"_sig,
        sRuleTarget
    ),
    SignatureHook::bind<FoxPickupPermissionHook>(
        "ShareableComponent::willPickup",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 44 88 4D 7F 4D 89 C7"_sig,
        sPickupTarget
    ),
    SignatureHook::bind<FoxPickupCountHook>(
        "ShareableComponent::getCountToPickUp",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 C6 48 89 55 E8"_sig,
        sCountTarget
    ),
    SignatureHook::bind<FoxPickupSlotHook>(
        "ShareableComponent::getSlotToSwap",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 88 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 00 01 00 00 FE FF FF FF 4C 89 C6 48 89 D3"_sig,
        sSlotTarget
    ),
    SignatureHook::bind<FoxPickupInventoryHook>(
        "ShareableComponent::itemBelongsInInventory",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF B3 01"_sig,
        sInventoryTarget
    ),
    SignatureHook::bind<FoxPickupWantHook>(
        "ShareableComponent::wantsMore",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 C6 48 89 CF"_sig,
        sWantTarget
    ),
    SignatureHook::bind<FoxPickupSurplusHook>(
        "ShareableComponent::hasSurplus",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 4C 89 4D 70 4C 89 C7"_sig,
        sSurplusTarget
    ),
};
} // namespace

ll::Expected<> registerFoxPickupHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterFoxPickupHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
