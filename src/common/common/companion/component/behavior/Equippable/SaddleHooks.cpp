#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/types/EquippableComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/EquippableComponent.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    EquippableSaddleChangedHook,
    ll::memory::HookPriority::Normal,
    ::EquippableComponent,
    &::EquippableComponent::onItemChanged,
    bool,
    Actor&           owner,
    uint64           slot,
    ItemStack const& item
) {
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

            return origin(owner, slot, saddle);
        }
    }

    return origin(owner, slot, item);
}

} // namespace companion
