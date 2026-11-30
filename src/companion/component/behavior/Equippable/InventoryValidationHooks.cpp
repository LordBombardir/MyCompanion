#include "companion/component/behavior/Equippable/EquipmentValidation.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/simulation/validation/ArmorContainerValidation.h>
#include <mc/world/inventory/simulation/validation/HorseEquipContainerValidation.h>
#include <mc/world/inventory/simulation/validation/OffhandContainerValidation.h>
#include <mc/world/item/ItemStackBase.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sOffhandTarget = nullptr;
void*            sSaddleTarget  = nullptr;
void*            sArmorTarget   = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    EquippableOffhandValidationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sOffhandTarget),
    bool,
    OffhandContainerValidation const& validation,
    ContainerScreenContext const&     context,
    int                               slot,
    ItemStackBase const&              item,
    int                               amount,
    bool                              isResult
) {
    if (sEnabled) {
        if (auto allowed =
                EquipmentValidation::allowsItem(context, ContainerEnumName::OffhandContainer, slot, item, amount)) {
            return *allowed;
        }
    }

    return origin(validation, context, slot, item, amount, isResult);
}

LL_STATIC_HOOK(
    EquippableSaddleValidationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSaddleTarget),
    bool,
    HorseEquipContainerValidation const& validation,
    ContainerScreenContext const&        context,
    int                                  slot,
    ItemStackBase const&                 item,
    int                                  amount,
    bool                                 isResult
) {
    if (sEnabled) {
        if (auto allowed =
                EquipmentValidation::allowsItem(context, ContainerEnumName::HorseEquipContainer, slot, item, amount)) {
            return *allowed && !validation.mSaddleAllowedItems->empty();
        }
    }

    return origin(validation, context, slot, item, amount, isResult);
}

LL_STATIC_HOOK(
    ArmorContainerValidationIsItemAllowedInSlotHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sArmorTarget),
    bool,
    ArmorContainerValidation const& validation,
    ContainerScreenContext const&   context,
    int                             slot,
    ItemStackBase const&            item,
    int                             amount,
    bool                            isResult
) {
    if (sEnabled
        && !EquippableBehavior::allowsContainerItem(ContainerEnumName::ArmorContainer, item, context.mPlayer)) {
        return false;
    }
    return origin(validation, context, slot, item, amount, isResult);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the offhand, horse equipment and armor slot validators.
constexpr std::array kHooks{
    SignatureHook::bind<EquippableOffhandValidationHook>(
        "OffhandContainerValidation::isItemAllowedInSlot",
        "56 48 83 EC 20 4C 89 CE 49 8B 01 48 8B 40 28 4C 89 C9 FF 15 ?? ?? ?? ?? 89 C1 B0 01 84 C9 74 ??"_sig,
        sOffhandTarget
    ),
    SignatureHook::bind<EquippableSaddleValidationHook>(
        "HorseEquipContainerValidation::isItemAllowedInSlot",
        "55 41 56 56 57 53 48 83 EC 50 48 8D 6C 24 50 48 C7 45 F8 FE FF FF FF 83 7D 50 01 75 ?? 48 89 CE"_sig,
        sSaddleTarget
    ),
    SignatureHook::bind<ArmorContainerValidationIsItemAllowedInSlotHook>(
        "ArmorContainerValidation::isItemAllowedInSlot",
        "56 57 48 83 EC 28 83 7C 24 60 01 75 ?? 4C 89 CF 44 89 C6 4C 89 C9 E8 ?? ?? ?? ?? 84 C0 74 ??"_sig,
        sArmorTarget
    ),
};
} // namespace

ll::Expected<> registerEquipmentValidationHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterEquipmentValidationHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
