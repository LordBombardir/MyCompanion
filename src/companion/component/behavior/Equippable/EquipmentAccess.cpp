#include "companion/component/behavior/Equippable/EquipmentAccess.h"

#include "companion/component/behavior/Equippable/SlotUtils.h"

#include <mc/entity/components_json_legacy/ContainerComponent.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/item/ItemDescriptor.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/Level.h>

#include <algorithm>

namespace companion {

Actor* EquipmentAccess::getOwner(ContainerScreenContext const& context) {
    auto const* id = std::get_if<ActorUniqueID>(&context.mOwner.get());
    return context.mPlayer && id ? context.mPlayer->getLevel().fetchEntity(*id, false) : nullptr;
}

bool EquipmentAccess::hasSaddleSlot(Actor const& actor) {
    if (actor.isPlayer() || actor.getEquipSlots() < 1) {
        return false;
    }

    auto const* allowed = actor.tryGetEquippableSlotAllowedItems(0);
    if (!allowed || allowed->empty()) {
        return false;
    }

    ItemStack saddle;
    saddle.reinit("minecraft:saddle", 1, 0);

    auto const descriptor = saddle.getDescriptor();
    return std::any_of(allowed->begin(), allowed->end(), [&](auto const& item) {
        return item.sameItem(descriptor, true);
    });
}

ItemStack const* EquipmentAccess::getItem(Actor const& actor, SharedTypes::Legacy::EquipmentSlot slot) {
    if (auto armor = toArmorSlot(slot)) {
        return &actor.getArmor(*armor);
    }

    if (slot == SharedTypes::Legacy::EquipmentSlot::Offhand) {
        return &actor.getOffhandSlot();
    }

    if (slot == SharedTypes::Legacy::EquipmentSlot::Saddle && hasSaddleSlot(actor)) {
        if (auto container = actor.getEntityContext().tryGetComponent<::ContainerComponent>();
            container && container->mContainer->getContainerSize() > 0) {
            return &container->mContainer->getItem(0);
        }
    }

    return nullptr;
}

bool EquipmentAccess::setItem(Actor& actor, SharedTypes::Legacy::EquipmentSlot slot, ItemStack const& item) {
    if (auto armor = toArmorSlot(slot)) {
        actor.setArmor(*armor, item);
        return true;
    }

    if (slot == SharedTypes::Legacy::EquipmentSlot::Offhand) {
        actor.setOffhandSlot(item);
        return true;
    }

    if (slot == SharedTypes::Legacy::EquipmentSlot::Saddle && hasSaddleSlot(actor)) {
        if (auto container = actor.getEntityContext().tryGetComponent<::ContainerComponent>();
            container && container->mContainer->getContainerSize() > 0) {
            container->mContainer->setItem(0, item);
            return true;
        }
    }

    return false;
}

} // namespace companion
