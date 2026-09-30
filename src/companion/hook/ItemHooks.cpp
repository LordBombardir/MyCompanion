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
#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/component/types/UseCooldownComponent.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/TextFormatter.h"
#include "companion/hook/util/SlotUtils.h"

#include <ll/api/memory/Hook.h>

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/client/gui/screens/ItemRendererDataHelpers.h>
#include <mc/client/gui/screens/ScreenController.h>
#include <mc/client/gui/screens/controllers/ContainerScreenController.h>
#include <mc/client/gui/screens/controllers/HudScreenController.h>
#include <mc/client/gui/screens/models/ClientInstanceModel.h>
#include <mc/client/gui/screens/models/ClientInstanceScreenModel.h>
#include <mc/client/gui/screens/models/MinecraftScreenModel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/core/string/StringHash.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/Container.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerUISlot.h>
#include <mc/world/containers/SlotData.h>
#include <mc/world/containers/managers/controllers/HudContainerManagerController.h>
#include <mc/world/containers/managers/controllers/SelectedSlotInfo.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemGroup.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ItemUseMethod.h>
#include <mc/world/item/Rarity.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/level/Level.h>

#include <algorithm>
#include <cmath>
#include <sstream>

namespace companion {

namespace {

bool isCompanionComponentKey(std::string_view key) {
    if (key.starts_with('!')) {
        key.remove_prefix(1);
    }

    return ComponentRegistry::getInstance().find(key) != nullptr;
}

std::string filterHoverText(std::string const& text, ItemStackBase const& item, TooltipDisplay const& config) {
    if (config.hiddenComponents.empty() || text.empty()) {
        return text;
    }

    bool hideUnbreakable = false;
    bool hideLore        = false;

    for (auto const& comp : config.hiddenComponents) {
        std::string_view name = comp;
        if (name.starts_with("minecraft:")) {
            name.remove_prefix(10);
        }
        if (name == "unbreakable") {
            hideUnbreakable = true;
        } else if (name == "lore") {
            hideLore = true;
        }
    }

    auto const loreList = hideLore ? item.getCustomLore() : std::vector<std::string>{};

    std::istringstream stream(text);
    std::string        line;
    std::string        result;

    while (std::getline(stream, line)) {
        if (line.empty()) {
            continue;
        }

        if (hideUnbreakable && line.find("Unbreakable") != std::string::npos) {
            continue;
        }

        if (hideLore && !loreList.empty()) {
            bool isLoreLine = false;
            for (auto const& l : loreList) {
                if (line.find(l) != std::string::npos) {
                    isLoreLine = true;
                    break;
                }
            }

            if (isLoreLine) {
                continue;
            }
        }

        if (!result.empty()) {
            result += '\n';
        }
        result += line;
    }

    return result;
}

thread_local ItemStackBase const* gActiveItemStack = nullptr;

struct ActiveItemStackGuard {
    ItemStackBase const* mOld{nullptr};
    explicit ActiveItemStackGuard(ItemStackBase const* stack) : mOld(gActiveItemStack) { gActiveItemStack = stack; }
    ~ActiveItemStackGuard() { gActiveItemStack = mOld; }

    ActiveItemStackGuard(ActiveItemStackGuard const&)            = delete;
    ActiveItemStackGuard& operator=(ActiveItemStackGuard const&) = delete;
    ActiveItemStackGuard(ActiveItemStackGuard&&)                 = delete;
    ActiveItemStackGuard& operator=(ActiveItemStackGuard&&)      = delete;
};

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
    ItemStackBaseGetIdAuxEnchantedHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getIdAuxEnchanted,
    int
) {
    int const idAux = origin();
    if (auto const glint = EnchantmentGlintOverrideComponent::get(*this)) {
        return *glint ? (idAux | 0x8000) : (idAux & ~0x8000);
    }

    return idAux;
}

LL_AUTO_STATIC_HOOK(
    ItemRendererDataSetItemRendererBindingsHook,
    ll::memory::HookPriority::Normal,
    &ItemRendererDataHelpers::setItemRendererBindings,
    void,
    ItemRendererData&    itemData,
    ItemStackBase const& item
) {
    origin(itemData, item);
    if (auto const glint = EnchantmentGlintOverrideComponent::get(item)) {
        if (*glint) {
            itemData.itemIdAux    = itemData.itemIdAux | 0x8000;
            itemData.bannerColors = "companion:glint";
        } else {
            itemData.itemIdAux    = itemData.itemIdAux & ~0x8000;
            itemData.bannerColors = "companion:no_glint";
        }
    }
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    HudScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    HudScreenController,
    &HudScreenController::$bind,
    bool,
    std::string const& collectionName,
    uint               collectionNameHash,
    int                collectionIndex,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    ItemStackBase const* stack = nullptr;

    if (mHudScreenManagerController) {
        stack = &mHudScreenManagerController->getItemStack(collectionName, collectionIndex);
    }

    if ((!stack || stack->isNull()) && mMinecraftScreenModel) {
        if (auto* player = mMinecraftScreenModel->getLocalPlayer()) {
            if (collectionIndex >= 0 && collectionIndex < 9) {
                stack = &player->getInventory().getItem(collectionIndex);
            }
        }
    }

    std::optional<ActiveItemStackGuard> guard;

    if (stack && !stack->isNull()
        && (bindingNameHash == StringHash("#item_durability_total_amount")
            || bindingNameHash == StringHash("#item_durability_current_amount")
            || bindingNameHash == StringHash("#item_durability_visible")
            || bindingName == "#item_durability_total_amount" || bindingName == "#item_durability_current_amount"
            || bindingName == "#item_durability_visible" || bindingNameOverride == "#item_durability_total_amount"
            || bindingNameOverride == "#item_durability_current_amount"
            || bindingNameOverride == "#item_durability_visible")) {
        guard.emplace(stack);
    }

    bool const result = origin(
        collectionName,
        collectionNameHash,
        collectionIndex,
        bindingName,
        bindingNameHash,
        bindingNameOverride,
        bag
    );

    if (bindingNameHash == StringHash("#item_renderer_data") || bindingName == "#item_renderer_data"
        || bindingNameOverride == "#item_renderer_data") {
        if (stack && !stack->isNull()) {
            if (auto const glint = EnchantmentGlintOverrideComponent::get(*stack)) {
                if (*glint) {
                    (*bag.mJsonValue)["#companion_glint"] = true;
                    (*bag.mJsonValue)["#banner_colors"]   = "companion:glint";
                } else {
                    (*bag.mJsonValue)["#companion_glint"] = false;
                    (*bag.mJsonValue)["#banner_colors"]   = "companion:no_glint";
                }
            } else if (bag.mJsonValue->isObject()) {
                bag.mJsonValue->removeMember("#companion_glint");
                bag.mJsonValue->removeMember("#banner_colors");
            }
        } else if (bag.mJsonValue->isObject()) {
            bag.mJsonValue->removeMember("#companion_glint");
            bag.mJsonValue->removeMember("#banner_colors");
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ScreenControllerBindSingleHook,
    ll::memory::HookPriority::Normal,
    ScreenController,
    &ScreenController::$bind,
    bool,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    ItemStackBase const* cursorStack = nullptr;

    if (_isContainerScreen()) {
        auto* containerScreen = static_cast<ContainerScreenController*>(static_cast<ScreenController*>(this));
        if (containerScreen->mClientInstanceScreenModel) {
            if (auto* player = containerScreen->mClientInstanceScreenModel->getLocalPlayer()) {
                auto const& cursorTemplate = player->mCursorSelectedItemGroup->mItemTemplate.get();
                if (!cursorTemplate.isNull() && cursorTemplate.mCount > 0) {
                    cursorStack = &cursorTemplate;
                } else {
                    auto const& uiItem =
                        player->mPlayerUIContainer->getItem(static_cast<int>(PlayerUISlot::CursorSelected));
                    if (!uiItem.isNull() && uiItem.mCount > 0) {
                        cursorStack = &uiItem;
                    }
                }
            }
        }
    }

    std::optional<ActiveItemStackGuard> guard;
    if (cursorStack && !cursorStack->isNull()) {
        if (bindingNameHash == StringHash("#selected_item_durability_visible")
            || bindingNameHash == StringHash("#selected_item_durability_total_amount")
            || bindingNameHash == StringHash("#selected_item_durability_current_amount")
            || bindingNameHash == StringHash("#inventory_selected_item")
            || bindingNameHash == StringHash("#item_durability_total_amount")
            || bindingNameHash == StringHash("#item_durability_current_amount")
            || bindingNameHash == StringHash("#item_durability_visible")
            || bindingName == "#selected_item_durability_visible"
            || bindingName == "#selected_item_durability_total_amount"
            || bindingName == "#selected_item_durability_current_amount" || bindingName == "#inventory_selected_item"
            || bindingName == "#item_durability_visible" || bindingName == "#item_durability_total_amount"
            || bindingName == "#item_durability_current_amount"
            || bindingNameOverride == "#selected_item_durability_visible"
            || bindingNameOverride == "#selected_item_durability_total_amount"
            || bindingNameOverride == "#selected_item_durability_current_amount"
            || bindingNameOverride == "#inventory_selected_item" || bindingNameOverride == "#item_durability_visible"
            || bindingNameOverride == "#item_durability_total_amount"
            || bindingNameOverride == "#item_durability_current_amount") {
            guard.emplace(cursorStack);
        }
    }

    bool const result = origin(bindingName, bindingNameHash, bindingNameOverride, bag);

    if (bindingNameHash == StringHash("#inventory_selected_item") || bindingName == "#inventory_selected_item"
        || bindingNameOverride == "#inventory_selected_item") {
        if (cursorStack && !cursorStack->isNull()) {
            if (auto const glint = EnchantmentGlintOverrideComponent::get(*cursorStack)) {
                if (bag.mJsonValue->isObject() && bag.mJsonValue->isMember("#item_id_aux")) {
                    int idAux = (*bag.mJsonValue)["#item_id_aux"].asInt(0);
                    if (*glint) {
                        idAux |= 0x8000;
                    } else {
                        idAux &= ~0x8000;
                    }

                    (*bag.mJsonValue)["#item_id_aux"] = idAux;
                }

                (*bag.mJsonValue)["#companion_glint"] = *glint;
                (*bag.mJsonValue)["#banner_colors"]   = *glint ? "companion:glint" : "companion:no_glint";
            } else if (bag.mJsonValue->isObject()) {
                bag.mJsonValue->removeMember("#companion_glint");
                bag.mJsonValue->removeMember("#banner_colors");
            }
        } else if (bag.mJsonValue->isObject()) {
            bag.mJsonValue->removeMember("#companion_glint");
            bag.mJsonValue->removeMember("#banner_colors");
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    ScreenController,
    &ScreenController::$bind,
    bool,
    std::string const& collectionName,
    uint               collectionNameHash,
    int                collectionIndex,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    std::optional<ActiveItemStackGuard> guard;

    if (bindingNameHash == StringHash("#item_durability_total_amount")
        || bindingNameHash == StringHash("#item_durability_current_amount")
        || bindingNameHash == StringHash("#item_durability_visible") || bindingName == "#item_durability_total_amount"
        || bindingName == "#item_durability_current_amount" || bindingName == "#item_durability_visible"
        || bindingNameOverride == "#item_durability_total_amount"
        || bindingNameOverride == "#item_durability_current_amount"
        || bindingNameOverride == "#item_durability_visible") {
        if (_isContainerScreen()) {
            auto* containerScreen = static_cast<ContainerScreenController*>(static_cast<ScreenController*>(this));

            auto const& item = containerScreen->_getVisualItemStack(collectionName, collectionIndex);
            if (!item.isNull()) {
                guard.emplace(&item);
            }
        }
    }

    return origin(
        collectionName,
        collectionNameHash,
        collectionIndex,
        bindingName,
        bindingNameHash,
        bindingNameOverride,
        bag
    );
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    InventoryItemRendererUpdateHook,
    ll::memory::HookPriority::Normal,
    InventoryItemRenderer,
    &InventoryItemRenderer::_update,
    bool,
    InventoryItemRenderer::UpdateData const& data
) {
    bool const result = origin(data);

    if (data.mOwnerPropertyBag) {
        auto const&         json = *data.mOwnerPropertyBag->mJsonValue;
        std::optional<bool> glintOverride;

        if (json.isMember("#companion_glint")) {
            glintOverride = json["#companion_glint"].asBool(false);
        } else if (json.isMember("#banner_colors")) {
            auto const colors = json["#banner_colors"].asString("");
            if (colors == "companion:no_glint") {
                glintOverride = false;
            } else if (colors == "companion:glint") {
                glintOverride = true;
            }
        }

        if (glintOverride.has_value()) {
            mIsEnchanted = *glintOverride;
        }
    }

    return result;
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
    ClientInstanceModelGetFormattedHoverTextHook,
    ll::memory::HookPriority::Normal,
    ClientInstanceModel,
    &ClientInstanceModel::$getFormattedHoverText,
    std::string,
    ItemStackBase const& item,
    bool const           showCategory
) {
    if (auto const tooltip = TooltipDisplayComponent::get(item)) {
        if (tooltip->hideTooltip) {
            return "";
        }

        auto text = origin(item, showCategory);
        return filterHoverText(text, item, *tooltip);
    }

    return origin(item, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetFormattedHovertextHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getFormattedHovertext,
    Bedrock::Safety::RedactableString,
    Level& level,
    bool   showCategory
) {
    if (auto const tooltip = TooltipDisplayComponent::get(*this)) {
        if (tooltip->hideTooltip) {
            return Bedrock::Safety::RedactableString("");
        }
    }

    ActiveItemStackGuard const guard(this);
    return origin(level, showCategory);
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
    ItemStackBaseIsOnCooldownHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isOnCooldown,
    bool,
    Player&                       player,
    SharedTypes::ItemCooldownType type
) {
    if (auto const cd = UseCooldownComponent::get(*this)) {
        HashedString const category =
            cd->cooldownGroup ? HashedString(*cd->cooldownGroup) : HashedString(getRawNameId());
        if (player.getItemCooldownLeft(category) > 0) {
            return true;
        }
    }

    return origin(player, type);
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

} // namespace companion
