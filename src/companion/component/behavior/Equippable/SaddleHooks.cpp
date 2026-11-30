#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/EquippableComponent.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sChangedTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    EquippableSaddleChangedHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sChangedTarget),
    bool,
    ::EquippableComponent const& component,
    Actor&                       owner,
    uint64                       slot,
    ItemStack const&             item
) {
    if (!sEnabled) return origin(component, owner, slot, item);
    // Client actors receive runtime slot data but do not own server event definitions.
    if (!owner.mCurrentDescription.get()) {
        return false;
    }

    if (slot == 0 && !item.isNull() && item.mCount == 1) {
        if (auto eq = companion::EquippableComponent::get(item);
            eq && eq->slot == SharedTypes::Legacy::EquipmentSlot::Saddle && eq->canBeEquippedBy(owner)
            && EquipmentAccess::hasSaddleSlot(owner)) {
            // This callback only tests the descriptor to select the actor's native
            // on_equip/on_unequip trigger. Keep the real item in its container;
            // a saddle descriptor lets the native on_equip event mark it rideable.
            ItemStack saddle;
            saddle.reinit("minecraft:saddle", 1, 0);

            return origin(component, owner, slot, saddle);
        }
    }

    return origin(component, owner, slot, item);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the native EquippableComponent::onItemChanged.
constexpr std::array kHooks{SignatureHook::bind<EquippableSaddleChangedHook>(
    "EquippableComponent::onItemChanged",
    "55 41 57 41 56 56 57 53 48 81 EC 88 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 00 FE FF FF FF 80 BA DC 01 00 00 01"_sig,
    sChangedTarget
)};
} // namespace

ll::Expected<> registerSaddleChangedHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterSaddleChangedHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
