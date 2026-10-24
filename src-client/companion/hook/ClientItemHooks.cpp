#include "companion/component/types/EnchantmentGlintOverrideComponent.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/component/types/UseCooldownComponent.h"
#include "companion/hook/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/shared_types/item/ItemCooldownType.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/level/Level.h>

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/client/gui/screens/ItemRendererDataHelpers.h>
#include <mc/client/gui/screens/ScreenController.h>
#include <mc/client/gui/screens/controllers/ContainerScreenController.h>
#include <mc/client/gui/screens/controllers/HudScreenController.h>
#include <mc/client/gui/screens/controllers/MinecraftScreenController.h>
#include <mc/client/gui/screens/models/ClientInstanceModel.h>
#include <mc/client/gui/screens/models/ClientInstanceScreenModel.h>
#include <mc/client/gui/screens/models/MinecraftScreenModel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/deps/core/string/StringHash.h>
#include <mc/deps/json/Value.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/actor/player/PlayerUISlot.h>
#include <mc/world/containers/SlotData.h>
#include <mc/world/containers/controllers/AutoPlaceItem.h>
#include <mc/world/containers/controllers/AutoPlaceResult.h>
#include <mc/world/containers/controllers/ItemTakeType.h>
#include <mc/world/containers/controllers/ItemTransferAmount.h>
#include <mc/world/containers/managers/controllers/ContainerManagerController.h>
#include <mc/world/containers/managers/controllers/HudContainerManagerController.h>
#include <mc/world/containers/managers/controllers/ItemSpecialLocation.h>
#include <mc/world/containers/managers/controllers/ItemTransferType.h>
#include <mc/world/containers/managers/controllers/SelectedSlotInfo.h>
#include <mc/world/item/ItemGroup.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemStackBase.h>

#include <algorithm>
#include <cstring>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

ItemTransferAmount::ItemTransferAmount() { std::memset(static_cast<void*>(this), 0, sizeof(ItemTransferAmount)); }

ItemTransferAmount::ItemTransferAmount(ItemTransferAmount const& other) {
    std::memcpy(static_cast<void*>(this), static_cast<void const*>(&other), sizeof(ItemTransferAmount));
}

ItemTransferAmount& ItemTransferAmount::operator=(ItemTransferAmount const& other) {
    if (this != &other) {
        std::memcpy(static_cast<void*>(this), static_cast<void const*>(&other), sizeof(ItemTransferAmount));
    }
    return *this;
}

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGroupCtorHook,
    ll::memory::HookPriority::Normal,
    ItemGroup,
    &ItemGroup::$ctor,
    void*,
    ItemInstance const& item,
    int                 count
) {
    ActiveItemStackGuard const guard(&item);
    auto*                      result = origin(item, count);
    if (auto const size = MaxStackSizeComponent::get(item)) {
        mStackSize = std::clamp(count, 0, std::clamp(*size, 1, 99));
    }
    return result;
}

namespace {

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

} // namespace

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

    if (stack && !stack->isNull()) {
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

    if (bindingNameHash == StringHash("#inventory_stack_count")
        || bindingNameHash == 0x3de8e445u
        || bindingNameHash == StringHash("#item_stack_count")
        || bindingNameHash == 0xd65cac6eu
        || bindingName == "#inventory_stack_count" || bindingName == "#item_stack_count"
        || bindingNameOverride == "#inventory_stack_count" || bindingNameOverride == "#item_stack_count") {
        std::string const& prop = !bindingNameOverride.empty() ? bindingNameOverride : bindingName;
        if (bag.mJsonValue->isObject()) {
            if (stack && !stack->isNull() && stack->mCount > 1) {
                (*bag.mJsonValue)[prop] = std::to_string(static_cast<int>(stack->mCount));
            } else {
                (*bag.mJsonValue)[prop] = "";
            }
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MinecraftScreenControllerBindSingleHook,
    ll::memory::HookPriority::Normal,
    MinecraftScreenController,
    &MinecraftScreenController::$bind,
    bool,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    LocalPlayer*         localPlayer = nullptr;
    ItemStackBase const* cursorStack = nullptr;

    if (_isContainerScreen()) {
        auto* containerScreen = static_cast<ContainerScreenController*>(static_cast<MinecraftScreenController*>(this));
        if (containerScreen->mClientInstanceScreenModel) {
            localPlayer = containerScreen->mClientInstanceScreenModel->getLocalPlayer();
            if (localPlayer) {
                auto const& uiItem =
                    localPlayer->mPlayerUIContainer->getItem(static_cast<int>(PlayerUISlot::CursorSelected));
                if (!uiItem.isNull() && uiItem.mCount > 0) {
                    cursorStack = &uiItem;
                } else {
                    auto const& cursorTemplate = localPlayer->mCursorSelectedItemGroup->mItemTemplate.get();
                    if (!cursorTemplate.isNull() && cursorTemplate.mCount > 0) {
                        cursorStack = &cursorTemplate;
                    }
                }
            }
        }
    }

    std::optional<ActiveItemStackGuard> guard;
    if (cursorStack && !cursorStack->isNull()) {
        guard.emplace(cursorStack);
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

    if (bindingNameHash == StringHash("#inventory_selected_item_stack_count")
        || bindingNameHash == 0x57c18d4fu
        || bindingName == "#inventory_selected_item_stack_count"
        || bindingNameOverride == "#inventory_selected_item_stack_count") {
        int cursorCount = 0;
        if (localPlayer) {
            if (localPlayer->mCursorSelectedItemGroup->mStackSize.get().has_value()) {
                cursorCount = *localPlayer->mCursorSelectedItemGroup->mStackSize.get();
            } else {
                auto const& uiItem =
                    localPlayer->mPlayerUIContainer->getItem(static_cast<int>(PlayerUISlot::CursorSelected));
                if (!uiItem.isNull()) {
                    cursorCount = static_cast<int>(uiItem.mCount);
                }
            }
        }
        if (cursorCount <= 0 && cursorStack && !cursorStack->isNull()) {
            cursorCount = static_cast<int>(cursorStack->mCount);
        }

        std::string const& prop = !bindingNameOverride.empty() ? bindingNameOverride : bindingName;
        if (bag.mJsonValue->isObject()) {
            if (cursorCount > 1) {
                (*bag.mJsonValue)[prop] = std::to_string(cursorCount);
            } else {
                (*bag.mJsonValue)[prop] = "";
            }
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MinecraftScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    MinecraftScreenController,
    &MinecraftScreenController::$bind,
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

    if (_isContainerScreen()) {
        auto* containerScreen = static_cast<ContainerScreenController*>(static_cast<MinecraftScreenController*>(this));
        auto const& item      = containerScreen->_getVisualItemStack(collectionName, collectionIndex);
        if (!item.isNull()) {
            guard.emplace(&item);
        }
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

    if (bindingNameHash == StringHash("#inventory_stack_count")
        || bindingNameHash == 0x3de8e445u
        || bindingNameHash == StringHash("#item_stack_count")
        || bindingNameHash == 0xd65cac6eu
        || bindingName == "#inventory_stack_count" || bindingName == "#item_stack_count"
        || bindingNameOverride == "#inventory_stack_count" || bindingNameOverride == "#item_stack_count") {
        if (_isContainerScreen()) {
            auto* containerScreen =
                static_cast<ContainerScreenController*>(static_cast<MinecraftScreenController*>(this));
            auto const&        item = containerScreen->_getVisualItemStack(collectionName, collectionIndex);
            std::string const& prop = !bindingNameOverride.empty() ? bindingNameOverride : bindingName;
            if (bag.mJsonValue->isObject()) {
                if (!item.isNull() && item.mCount > 1) {
                    (*bag.mJsonValue)[prop] = std::to_string(static_cast<int>(item.mCount));
                } else {
                    (*bag.mJsonValue)[prop] = "";
                }
            }
        }
    }

    return result;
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
    ContainerManagerControllerHandleTakeAllHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeAll,
    bool,
    ::SlotData const& dstSlot,
    ::SlotData const& srcSlot
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, srcSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerTransferHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::_transfer,
    bool,
    ItemTransferType   transferType,
    SlotData const&    dstSlot,
    SlotData const&    srcSlot,
    ItemTransferAmount transferAmount,
    bool               allowSwap,
    bool               allowVisualOnlySameItemSwap
) {
    ItemStack const            stack = _getItem(srcSlot, true);
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(transferType, dstSlot, srcSlot, transferAmount, allowSwap, allowVisualOnlySameItemSwap);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerTransferSpecialHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::_transferSpecial,
    bool,
    SlotData const&     srcSlot,
    ItemTransferAmount  transferAmount,
    ItemSpecialLocation location
) {
    ItemStack const            stack = _getItem(srcSlot, true);
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(srcSlot, transferAmount, location);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandlePlaceAllHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handlePlaceAll,
    bool,
    ::SelectedSlotInfo const& selected,
    ::SlotData const&         dstSlot
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(selected.mSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(selected, dstSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleTakeAmountHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeAmount,
    bool,
    ::SlotData const& dstSlot,
    int               amount,
    ::SlotData const& srcSlot
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, amount, srcSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleTakeHalfHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeHalf,
    bool,
    ::SlotData const& dstSlot,
    ::SlotData const& srcSlot
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, srcSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandlePlaceOneHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handlePlaceOne,
    bool,
    ::SlotData const& srcSlot,
    ::SlotData const& dstSlot
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, dstSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandlePlaceAmountHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handlePlaceAmount,
    bool,
    ::SlotData const& srcSlot,
    int               amount,
    ::SlotData const& dstSlot
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, amount, dstSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleCoalesceHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleCoalesce,
    bool,
    ::SlotData const&                   dstSlot,
    ::std::vector<::std::string> const& coalesceOrder,
    ::std::string const&                coalesceSrc
) {
    ItemStack targetItem;
    auto const& dstItem = _getItem(dstSlot, true);
    if (!dstItem.isNull() && dstItem.mCount > 0) {
        targetItem = dstItem;
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, coalesceOrder, coalesceSrc);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleAutoPlaceHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleAutoPlace,
    int,
    ::SlotData const&                     srcSlot,
    int                                   amount,
    ::std::vector<::AutoPlaceItem> const& autoPlaceOrder,
    ::std::vector<::AutoPlaceResult>&     destinations
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, amount, autoPlaceOrder, destinations);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleAutoPlaceStackHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleAutoPlaceStack,
    int,
    ::SlotData const&                     srcSlot,
    ::ItemTakeType                        takeType,
    ::std::vector<::AutoPlaceItem> const& autoPlaceOrder,
    ::std::vector<::AutoPlaceResult>&     destinations
) {
    ItemStack targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, takeType, autoPlaceOrder, destinations);
}

} // namespace companion
