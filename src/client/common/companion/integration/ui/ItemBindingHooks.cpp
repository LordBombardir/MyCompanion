
#include "companion/component/behavior/EnchantmentGlintOverride/GlintBindings.h"
#include "companion/component/behavior/ItemModel/ItemModelGuiBindings.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiBindings.h"
#include "companion/component/behavior/MaxStackSize/StackCountBindings.h"
#include "companion/component/behavior/Profile/ProfileBindings.h"
#include "companion/component/behavior/TooltipDisplay/TooltipBindings.h"
#include "companion/interop/ScreenModelClient.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/screens/controllers/ContainerScreenController.h>
#include <mc/client/gui/screens/controllers/HudScreenController.h>
#include <mc/client/gui/screens/controllers/MinecraftScreenController.h>
#include <mc/client/gui/screens/models/ClientInstanceScreenModel.h>
#include <mc/client/gui/screens/models/MinecraftScreenModel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/deps/core/string/StringHash.h>
#include <mc/deps/json/Value.h>
#include <mc/world/SimpleContainer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/actor/player/PlayerUISlot.h>
#include <mc/world/containers/managers/controllers/HudContainerManagerController.h>
#include <mc/world/item/ItemGroup.h>
#include <mc/world/item/ItemStackBase.h>
#include <optional>
#include <string>

namespace companion {
static bool needsItem(std::string const& name, uint hash, std::string const& overrideName) {
    // Labels, highlights, search/category state and scrolling never read item
    // components. Do not resolve a creative inventory stack for those bindings.
    auto relevant = [](std::string const& key) {
        return key == "#item_renderer_data" || key == "#inventory_stack_count" || key == "#item_stack_count"
            || key == "#inventory_selected_item" || key == "#inventory_selected_item_stack_count"
            || key.ends_with("banner_patterns") || key.ends_with("item_id_aux");
    };

    return relevant(name) || relevant(overrideName) || hash == StringHash("#item_renderer_data")
        || hash == StringHash("#inventory_stack_count") || hash == StringHash("#item_stack_count")
        || hash == StringHash("#inventory_selected_item") || hash == StringHash("#inventory_selected_item_stack_count")
        || hash == StringHash("#inventory_selected_banner_patterns") || hash == StringHash("#banner_patterns")
        || hash == StringHash("#item_id_aux");
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    HudScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    HudScreenController,
    static_cast<bool (HudScreenController::*)(
        std::string const&,
        uint,
        int,
        std::string const&,
        uint,
        std::string const&,
        UIPropertyBag&
    )>(&HudScreenController::$bind),
    bool,
    std::string const& collectionName,
    uint               collectionNameHash,
    int                collectionIndex,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    if (!needsItem(bindingName, bindingNameHash, bindingNameOverride)) {
        bool const result = origin(
            collectionName,
            collectionNameHash,
            collectionIndex,
            bindingName,
            bindingNameHash,
            bindingNameOverride,
            bag
        );
        return result;
    }

    ItemStackBase const* stack = nullptr;

    if (mHudScreenManagerController) {
        stack = &mHudScreenManagerController->getItemStack(collectionName, collectionIndex);
    }

    if ((!stack || stack->isNull()) && collectionIndex >= 0 && collectionIndex < 9 && mMinecraftScreenModel) {
        if (auto* player = getScreenLocalPlayer(*mMinecraftScreenModel)) {
            stack = &player->getInventory().getItem(collectionIndex);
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

    bool const changed = [&] {
        GlintBindings::applyCollection(stack, bindingName, bindingNameHash, bindingNameOverride, bag);
        StackCountBindings::applyCollection(stack, bindingName, bindingNameHash, bindingNameOverride, bag);

        bool const profileChanged = ProfileBindings::applyToRenderer(stack, bag);
        bool const compassChanged = LodestoneGuiBindings::applyToRenderer(stack, bag);
        bool const visualChanged  = ItemModelGuiBindings::applyToRenderer(stack, bag);

        return profileChanged || compassChanged || visualChanged;
    }();

    return result || changed;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MinecraftScreenControllerBindSingleHook,
    ll::memory::HookPriority::Normal,
    MinecraftScreenController,
    static_cast<bool (MinecraftScreenController::*)(std::string const&, uint, std::string const&, UIPropertyBag&)>(
        &MinecraftScreenController::$bind
    ),
    bool,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    if (!needsItem(bindingName, bindingNameHash, bindingNameOverride)) {
        bool const result = origin(bindingName, bindingNameHash, bindingNameOverride, bag);
        if (_isContainerScreen()) {
            auto const& container =
                static_cast<ContainerScreenController const&>(static_cast<MinecraftScreenController const&>(*this));
            return TooltipBindings::apply(container, bindingName, bindingNameOverride, bag) || result;
        }

        return result;
    }

    LocalPlayer*         localPlayer = nullptr;
    ItemStackBase const* cursorStack = nullptr;

    if (_isContainerScreen()) {
        auto* containerScreen = static_cast<ContainerScreenController*>(static_cast<MinecraftScreenController*>(this));
        if (containerScreen->mClientInstanceScreenModel) {
            localPlayer = getScreenLocalPlayer(*containerScreen->mClientInstanceScreenModel);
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

    bool const changed = [&] {
        GlintBindings::applyCursor(cursorStack, bindingName, bindingNameHash, bindingNameOverride, bag);
        StackCountBindings::applyCursor(
            localPlayer,
            cursorStack,
            bindingName,
            bindingNameHash,
            bindingNameOverride,
            bag
        );

        bool profileChanged = false;
        bool compassChanged = false;
        bool visualChanged  = false;

        if (bindingNameHash == StringHash("#inventory_selected_item") || bindingName == "#inventory_selected_item"
            || bindingNameHash == StringHash("#inventory_selected_banner_patterns")
            || bindingName == "#inventory_selected_banner_patterns") {
            profileChanged = ProfileBindings::applyToRenderer(cursorStack, bag);
            compassChanged = LodestoneGuiBindings::applyToRenderer(cursorStack, bag);
            visualChanged  = ItemModelGuiBindings::applyToRenderer(cursorStack, bag);
        }

        bool tooltipChanged = false;
        if (_isContainerScreen()) {
            auto const& container =
                static_cast<ContainerScreenController const&>(static_cast<MinecraftScreenController const&>(*this));
            tooltipChanged = TooltipBindings::apply(container, bindingName, bindingNameOverride, bag);
        }

        return profileChanged || compassChanged || visualChanged || tooltipChanged;
    }();

    return result || changed;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MinecraftScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    MinecraftScreenController,
    static_cast<bool (MinecraftScreenController::*)(
        std::string const&,
        uint,
        int,
        std::string const&,
        uint,
        std::string const&,
        UIPropertyBag&
    )>(&MinecraftScreenController::$bind),
    bool,
    std::string const& collectionName,
    uint               collectionNameHash,
    int                collectionIndex,
    std::string const& bindingName,
    uint               bindingNameHash,
    std::string const& bindingNameOverride,
    UIPropertyBag&     bag
) {
    if (!needsItem(bindingName, bindingNameHash, bindingNameOverride)) {
        bool const result = origin(
            collectionName,
            collectionNameHash,
            collectionIndex,
            bindingName,
            bindingNameHash,
            bindingNameOverride,
            bag
        );
        if (_isContainerScreen()) {
            auto const& container =
                static_cast<ContainerScreenController const&>(static_cast<MinecraftScreenController const&>(*this));
            return TooltipBindings::apply(container, bindingName, bindingNameOverride, bag) || result;
        }

        return result;
    }

    std::optional<ActiveItemStackGuard> guard;
    ItemStackBase const*                visualItem = nullptr;

    if (_isContainerScreen()) {
        auto* containerScreen = static_cast<ContainerScreenController*>(static_cast<MinecraftScreenController*>(this));
        auto const& item      = containerScreen->_getVisualItemStack(collectionName, collectionIndex);

        visualItem = &item;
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

    bool const changed = [&] {
        if (visualItem) {
            auto* containerScreen =
                static_cast<ContainerScreenController*>(static_cast<MinecraftScreenController*>(this));

            // origin only binds properties; the scoped source stack stays valid.
            auto const& item = *visualItem;
            StackCountBindings::applyCollection(&item, bindingName, bindingNameHash, bindingNameOverride, bag);

            bool const profileChanged = ProfileBindings::applyToRenderer(&item, bag);
            bool const compassChanged = LodestoneGuiBindings::applyToRenderer(&item, bag);
            bool const visualChanged  = ItemModelGuiBindings::applyToRenderer(&item, bag);
            bool const tooltipChanged = TooltipBindings::apply(*containerScreen, bindingName, bindingNameOverride, bag);

            return profileChanged || compassChanged || visualChanged || tooltipChanged;
        }

        return false;
    }();

    return result || changed;
}

} // namespace companion
