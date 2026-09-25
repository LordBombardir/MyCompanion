#include "mod/component/ComponentPatch.h"
#include "mod/component/ComponentRegistry.h"
#include "mod/component/ComponentStorage.h"
#include "mod/component/types/EquippableComponent.h"
#include "mod/component/types/GliderComponent.h"
#include "mod/component/util/NbtUtils.h"
#include "mod/hook/util/SlotUtils.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

namespace {

bool isCompanionComponentKey(std::string_view key) {
    if (key.starts_with('!')) {
        key.remove_prefix(1);
    }

    return ComponentRegistry::getInstance().find(key) != nullptr;
}

} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseAddComponentsHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::addComponents,
    bool,
    Json::Value const& root,
    std::string&       errorMsg
) {
    if (!root.isObject()) {
        return origin(root, errorMsg);
    }

    CompoundTag ourPatchTag;
    Json::Value vanillaComponents(Json::ValueType::ObjectValue);

    auto const memberNames = root.getMemberNames();
    for (auto const& name : memberNames) {
        Json::Value const& memberVal = root[name];

        if (name == ComponentStorage::kComponentsKey || name == "components") {
            if (memberVal.isObject()) {
                for (auto const& innerName : memberVal.getMemberNames()) {
                    auto converted = nbt::fromJson(memberVal[innerName]);
                    if (!converted) {
                        errorMsg = fmt::format("{}: {}", innerName, converted.error().message());
                        return false;
                    }

                    ourPatchTag[innerName] = std::move(*converted);
                }
            }

            continue;
        }

        if (isCompanionComponentKey(name)) {
            auto converted = nbt::fromJson(memberVal);
            if (!converted) {
                errorMsg = fmt::format("{}: {}", name, converted.error().message());
                return false;
            }

            ourPatchTag[name] = std::move(*converted);
        } else {
            vanillaComponents[name] = memberVal;
        }
    }

    if (!ourPatchTag.empty()) {
        auto patch = ComponentPatch::parse(ourPatchTag);
        if (!patch) {
            errorMsg = patch.error().message();
            return false;
        }

        patch->applyTo(*this);
    }

    if (!vanillaComponents.empty()) {
        return origin(vanillaComponents, errorMsg);
    }

    return true;
}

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

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseMatchesEitherWearableCaseHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::matchesEitherWearableCase,
    bool,
    CompoundTag const* userData
) {
    if (origin(userData)) {
        return true;
    }

    if (auto const eq = EquippableComponent::get(*this)) {
        return toArmorSlot(eq->slot).has_value();
    }

    return false;
}

LL_AUTO_TYPE_STATIC_HOOK(
    ItemIsFlyEnabledHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::isFlyEnabled,
    bool,
    ItemInstance const& item
) {
    if (origin(item)) {
        return true;
    }

    if (!item.isNull() && item.mCount > 0 && item.mItem && GliderComponent::has(item)) {
        if (!item.isDamageableItem()) {
            return true;
        }

        return item.getDamageValue() < item.mItem->getMaxDamage() - 1;
    }

    return false;
}

} // namespace companion
