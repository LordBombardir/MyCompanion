#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/Equippable/SlotUtils.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/item/ItemStackBase.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sWearableTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetArmorSlotHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getArmorSlot,
    SharedTypes::Legacy::ArmorSlot
) {
    if (auto const eq = EquippableComponent::get(*this)) {
        if (auto const slot = toArmorSlot(eq->slot)) {
            return *slot;
        }
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsHumanoidWearableItemHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isHumanoidWearableItem,
    bool
) {
    if (origin()) {
        return true;
    }

    if (auto const eq = EquippableComponent::get(*this)) {
        using SharedTypes::Legacy::EquipmentSlot;
        if (eq->slot == EquipmentSlot::Head || eq->slot == EquipmentSlot::Torso || eq->slot == EquipmentSlot::Legs
            || eq->slot == EquipmentSlot::Feet) {
            return true;
        }
    }

    return false;
}

LL_STATIC_HOOK(
    ItemStackBaseMatchesEitherWearableCaseHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sWearableTarget),
    bool,
    ItemStackBase const& stack,
    CompoundTag const*   userData
) {
    if (origin(stack, userData)) {
        return true;
    }

    if (sEnabled) {
        if (auto const eq = EquippableComponent::get(stack)) return toArmorSlot(eq->slot).has_value();
    }

    return false;
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for ItemStackBase::matchesEitherWearableCase.
constexpr std::array kHooks{SignatureHook::bind<ItemStackBaseMatchesEitherWearableCaseHook>(
    "ItemStackBase::matchesEitherWearableCase",
    "56 57 48 83 EC 28 48 8B 41 08 48 85 C0 0F 84 ?? ?? ?? ?? 48 89 CE 48 8B 08 48 85 C9 0F 84 ?? ?? ?? ?? 48 89 D7 48 8B 01"_sig,
    sWearableTarget
)};
} // namespace

ll::Expected<> registerWearableHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterWearableHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
