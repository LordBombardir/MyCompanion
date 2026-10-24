#include "companion/component/ComponentPatch.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/component/ComponentStorage.h"
#include "companion/component/types/EnchantmentGlintOverrideComponent.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/ItemNameComponent.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/component/types/RarityComponent.h"
#include "companion/component/types/RepairCostComponent.h"
#include "companion/component/types/UseCooldownComponent.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/TextFormatter.h"
#include "companion/hook/ActiveItemStackGuard.h"
#include "companion/hook/ContainerStackLimitGuard.h"
#include "companion/hook/util/SlotUtils.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/core/math/Vec3.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/BucketItem.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemDescriptor.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ItemUseMethod.h>
#include <mc/world/item/NetworkItemStackDescriptor.h>
#include <mc/world/item/Rarity.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/Level.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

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

        short const maxDamage = static_cast<short>(MaxDamageComponent::get(item).value_or(item.mItem->getMaxDamage()));
        return item.getDamageValue() < maxDamage - 1;
    }

    return false;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemIsGlintHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$isGlint,
    bool,
    ItemStackBase const& stack
) {
    if (auto const glint = EnchantmentGlintOverrideComponent::get(stack)) {
        return *glint;
    }

    return origin(stack);
}


LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemBuildDescriptionNameHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$buildDescriptionName,
    std::string,
    ItemStackBase const& stack
) {
    if (auto const* nameTag = ItemNameComponent::get(stack)) {
        return TextFormatter::toLegacy(*nameTag);
    }

    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemBuildRedactedDescriptionNameHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$buildRedactedDescriptionName,
    Bedrock::Safety::RedactableString const,
    ItemStackBase const& stack
) {
    if (auto const* nameTag = ItemNameComponent::get(stack)) {
        return Bedrock::Safety::RedactableString(TextFormatter::toLegacy(*nameTag));
    }

    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseHurtAndBreakHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::hurtAndBreak,
    bool,
    int    deltaDamage,
    Actor* owner
) {
    ActiveItemStackGuard const guard(this);
    return origin(deltaDamage, owner);
}

LL_AUTO_TYPE_INSTANCE_HOOK(ItemGetMaxDamageHook, ll::memory::HookPriority::Normal, Item, &Item::$getMaxDamage, short) {
    if (gActiveItemStack && gActiveItemStack->mItem.get() == this) {
        if (auto const customMax = MaxDamageComponent::get(*gActiveItemStack)) {
            return static_cast<short>(std::clamp(*customMax, 1, 32767));
        }
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemGetMaxDamageHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$getMaxDamage,
    short
) {
    if (gActiveItemStack && gActiveItemStack->mItem.get() == static_cast<Item const*>(this)) {
        if (auto const customMax = MaxDamageComponent::get(*gActiveItemStack)) {
            return static_cast<short>(std::clamp(*customMax, 1, 32767));
        }
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetMaxStackSizeHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getMaxStackSize,
    uchar,
    ::ItemDescriptor const& descriptor
) {
    if (gActiveItemStack) {
        if (auto const customMax = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return static_cast<uchar>(std::clamp(*customMax, 1, 99));
        }
    }

    return origin(descriptor);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    BucketItemGetMaxStackSizeHook,
    ll::memory::HookPriority::Normal,
    BucketItem,
    &BucketItem::$getMaxStackSize,
    uchar,
    ::ItemDescriptor const& descriptor
) {
    if (gActiveItemStack) {
        if (auto const customMax = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return static_cast<uchar>(std::clamp(*customMax, 1, 99));
        }
    }

    return origin(descriptor);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsDamageableItemHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isDamageableItem,
    bool
) {
    if (MaxDamageComponent::get(*this).has_value()) {
        if (mUserData) {
            if (auto const* tag = mUserData->get("Unbreakable")) {
                if (tag->getId() == Tag::Type::Byte && static_cast<ByteTag const*>(tag)->data != 0) {
                    return false;
                }
                if (tag->getId() == Tag::Type::Int && static_cast<IntTag const*>(tag)->data != 0) {
                    return false;
                }
            }
        }
        return true;
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsDamagedHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isDamaged,
    bool
) {
    if (MaxDamageComponent::get(*this).has_value()) {
        if (!isDamageableItem()) {
            return false;
        }
        return getDamageValue() > 0;
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetMaxStackSizeHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getMaxStackSize,
    uchar
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        return static_cast<uchar>(std::clamp(*size, 1, 99));
    }

    if (gActiveItemStack && (isNull() || mCount <= 0)) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return static_cast<uchar>(std::clamp(*size, 1, 99));
        }
    }

    ActiveItemStackGuard const guard(this);
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseSetHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::set,
    void,
    int inCount
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        if (auto* context = gContainerStackLimitContext;
            context && !context->mConsumed && *size > 64 && inCount == 64 && context->mStack.mCount > 64
            && mItem.get() == context->mStack.mItem.get() && getAuxValue() == context->mStack.getAuxValue()
            && hasSameUserData(context->mStack)) {
            // Undo only SimpleContainer's one-time 64-item truncation of its local copy.
            context->mConsumed = true;
            inCount            = static_cast<int>(context->mStack.mCount);
        }
        if (inCount <= 0) {
            origin(0);
            return;
        }

        int const maxStack = std::clamp(*size, 1, 99);
        int const clamped  = std::min(inCount, maxStack);

        ActiveItemStackGuard const guard(this);
        origin(clamped);
        mCount = static_cast<uchar>(clamped);
        return;
    }

    ActiveItemStackGuard const guard(this);
    origin(inCount);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemActorPostNormalTickHook,
    ll::memory::HookPriority::Normal,
    ItemActor,
    &ItemActor::postNormalTick,
    void
) {
    // Merging queries Item::getMaxStackSize directly, before calling stack.set().
    // Keep a copy alive even if the tick removes or replaces the actor's stack.
    if (!MaxStackSizeComponent::get(mItem)) {
        origin();
        return;
    }

    ItemStack const stack = mItem;

    ActiveItemStackGuard const guard(&stack);
    origin();
}

LL_AUTO_TYPE_STATIC_HOOK(
    ItemStackFromDescriptorHook,
    ll::memory::HookPriority::Normal,
    ItemStack,
    &ItemStack::fromDescriptor,
    ItemStack,
    NetworkItemStackDescriptor const& descriptor,
    BlockPalette&                     palette,
    bool                              includeNetIds
) {
    auto result = origin(descriptor, palette, includeNetIds);
    // Network construction can clamp the count before loading the component NBT.
    // Preserve the server's count once that NBT is available, including net IDs.
    if (!result.isNull()) {
        if (auto const size = MaxStackSizeComponent::get(result)) {
            result.set(std::clamp(static_cast<int>(descriptor.mStackSize), 0, std::clamp(*size, 1, 99)));
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsStackableZeroArgsHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    static_cast<bool (ItemStackBase::*)() const>(&ItemStackBase::isStackable),
    bool
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        if (*size <= 1) {
            return false;
        }
        if (isDamageableItem() && isDamaged()) {
            return false;
        }

        return true;
    }

    ActiveItemStackGuard const guard(this);
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsStackableWithOtherHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    static_cast<bool (ItemStackBase::*)(ItemStackBase const&) const>(&ItemStackBase::isStackable),
    bool,
    ItemStackBase const& other
) {
    if (isNull() || mCount <= 0 || other.isNull() || other.mCount <= 0) {
        return false;
    }

    auto const thisSize  = MaxStackSizeComponent::get(*this);
    auto const otherSize = MaxStackSizeComponent::get(other);

    if (thisSize.has_value() || otherSize.has_value()) {
        int const maxThis  = thisSize.value_or(this->getMaxStackSize());
        int const maxOther = otherSize.value_or(other.getMaxStackSize());
        if (maxThis <= 1 || maxOther <= 1) {
            return false;
        }
        if (maxThis != maxOther) {
            return false;
        }
        if (thisSize != otherSize) {
            return false;
        }
        if (mItem.get() != other.mItem.get()) {
            return false;
        }
        if (isDamageableItem() && (isDamaged() || other.isDamaged())) {
            return false;
        }
        if (getAuxValue() != other.getAuxValue()) {
            return false;
        }
        if (!hasSameUserData(other)) {
            return false;
        }
        if (mCanPlaceOnHash != other.mCanPlaceOnHash || mCanDestroyHash != other.mCanDestroyHash) {
            return false;
        }

        return true;
    }

    return origin(other);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsFullStackHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isFullStack,
    bool
) {
    if (auto const size = MaxStackSizeComponent::get(*this)) {
        return mCount >= static_cast<uchar>(std::clamp(*size, 1, 99));
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetRarityHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getRarity,
    ::Rarity,
    ItemStackBase const& stack
) {
    if (auto const rarity = RarityComponent::get(stack)) {
        return static_cast<::Rarity>(*rarity);
    }

    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetHoverTextColorHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getHoverTextColor,
    std::string,
    ItemStackBase const& stack
) {
    if (auto const rarity = RarityComponent::get(stack)) {
        switch (*rarity) {
        case Rarity::Common:
            return "\xc2\xa7"
                   "f";
        case Rarity::Uncommon:
            return "\xc2\xa7"
                   "e";
        case Rarity::Rare:
            return "\xc2\xa7"
                   "b";
        case Rarity::Epic:
            return "\xc2\xa7"
                   "d";
        }
    }

    return origin(stack);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetBaseRepairCostHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getBaseRepairCost,
    int
) {
    if (auto const cost = RepairCostComponent::get(*this)) {
        return *cost;
    }

    return origin();
}


LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseStartCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::startCooldown,
    void,
    Player&                       player,
    SharedTypes::ItemCooldownType type
) {
    if (auto const cd = UseCooldownComponent::get(*this)) {
        int const durationTicks = static_cast<int>(std::round(cd->seconds * 20.0f));

        HashedString const category =
            cd->cooldownGroup ? HashedString(*cd->cooldownGroup) : HashedString(getRawNameId());
        player.startItemCooldown(category, durationTicks, true);
    }

    origin(player, type);
}


LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemUseTimeDepletedHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$useTimeDepleted,
    ItemUseMethod,
    ItemStack& inoutInstance,
    Level*     level,
    Player*    player
) {
    auto const result = origin(inoutInstance, level, player);

    if (player) {
        if (auto const cd = UseCooldownComponent::get(inoutInstance)) {
            int const durationTicks = static_cast<int>(std::round(cd->seconds * 20.0f));

            HashedString const category =
                cd->cooldownGroup ? HashedString(*cd->cooldownGroup) : HashedString(inoutInstance.getRawNameId());
            player->startItemCooldown(category, durationTicks, true);
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerCanStackInOffhandHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::canStackInOffhand,
    bool,
    ItemStack const& item
) {
    if (auto const size = MaxStackSizeComponent::get(item)) {
        if (*size <= 1) {
            return false;
        }

        auto const handEquip = getAllHandEquipment();
        if (handEquip.size() > 1 && handEquip[1]) {
            auto const& offhand = *handEquip[1];
            if (offhand.isNull() || offhand.mCount <= 0) {
                return false;
            }

            int const maxStack = std::clamp(*size, 1, 99);
            if (offhand.mCount >= maxStack) {
                return false;
            }
            if (!offhand.isStackable(item)) {
                return false;
            }

            return true;
        }

        return false;
    }

    return origin(item);
}

} // namespace companion
