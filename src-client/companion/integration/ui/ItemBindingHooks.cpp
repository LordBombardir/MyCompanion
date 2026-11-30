#include "companion/integration/ui/ItemBindingHooks.h"

#include "companion/component/behavior/EnchantmentGlintOverride/GlintBindings.h"
#include "companion/component/behavior/ItemModel/ItemModelGuiBindings.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiBindings.h"
#include "companion/component/behavior/MaxStackSize/StackCountBindings.h"
#include "companion/component/behavior/Profile/ProfileBindings.h"
#include "companion/component/behavior/TooltipDisplay/TooltipBindings.h"
#include "companion/interop/ScreenModelClient.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <array>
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
namespace {

void* sHudBindCollectionTarget    = nullptr;
void* sScreenBindSingleTarget     = nullptr;
void* sScreenBindCollectionTarget = nullptr;

bool needsItem(std::string const& name, uint hash, std::string const& overrideName) {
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

} // namespace

LL_STATIC_HOOK(
    HudScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sHudBindCollectionTarget),
    bool,
    HudScreenController& screen,
    std::string const&   collectionName,
    uint                 collectionNameHash,
    int                  collectionIndex,
    std::string const&   bindingName,
    uint                 bindingNameHash,
    std::string const&   bindingNameOverride,
    UIPropertyBag&       bag
) {
    if (!needsItem(bindingName, bindingNameHash, bindingNameOverride)) {
        bool const result = origin(
            screen,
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

    if (screen.mHudScreenManagerController) {
        stack = &screen.mHudScreenManagerController->getItemStack(collectionName, collectionIndex);
    }

    if ((!stack || stack->isNull()) && collectionIndex >= 0 && collectionIndex < 9 && screen.mMinecraftScreenModel) {
        if (auto* player = getScreenLocalPlayer(*screen.mMinecraftScreenModel)) {
            stack = &player->getInventory().getItem(collectionIndex);
        }
    }

    std::optional<ActiveItemStackGuard> guard;

    if (stack && !stack->isNull()) {
        guard.emplace(stack);
    }

    bool const result = origin(
        screen,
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

LL_STATIC_HOOK(
    MinecraftScreenControllerBindSingleHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sScreenBindSingleTarget),
    bool,
    MinecraftScreenController& screen,
    std::string const&         bindingName,
    uint                       bindingNameHash,
    std::string const&         bindingNameOverride,
    UIPropertyBag&             bag
) {
    if (!needsItem(bindingName, bindingNameHash, bindingNameOverride)) {
        bool const result = origin(screen, bindingName, bindingNameHash, bindingNameOverride, bag);
        if (screen._isContainerScreen()) {
            auto const& container = static_cast<ContainerScreenController const&>(screen);
            return TooltipBindings::apply(container, bindingName, bindingNameOverride, bag) || result;
        }

        return result;
    }

    LocalPlayer*         localPlayer = nullptr;
    ItemStackBase const* cursorStack = nullptr;

    if (screen._isContainerScreen()) {
        auto* containerScreen = static_cast<ContainerScreenController*>(&screen);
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

    bool const result = origin(screen, bindingName, bindingNameHash, bindingNameOverride, bag);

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
        if (screen._isContainerScreen()) {
            auto const& container = static_cast<ContainerScreenController const&>(screen);
            tooltipChanged = TooltipBindings::apply(container, bindingName, bindingNameOverride, bag);
        }

        return profileChanged || compassChanged || visualChanged || tooltipChanged;
    }();

    return result || changed;
}

LL_STATIC_HOOK(
    MinecraftScreenControllerBindCollectionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sScreenBindCollectionTarget),
    bool,
    MinecraftScreenController& screen,
    std::string const&         collectionName,
    uint                       collectionNameHash,
    int                        collectionIndex,
    std::string const&         bindingName,
    uint                       bindingNameHash,
    std::string const&         bindingNameOverride,
    UIPropertyBag&             bag
) {
    if (!needsItem(bindingName, bindingNameHash, bindingNameOverride)) {
        bool const result = origin(
            screen,
            collectionName,
            collectionNameHash,
            collectionIndex,
            bindingName,
            bindingNameHash,
            bindingNameOverride,
            bag
        );
        if (screen._isContainerScreen()) {
            auto const& container = static_cast<ContainerScreenController const&>(screen);
            return TooltipBindings::apply(container, bindingName, bindingNameOverride, bag) || result;
        }

        return result;
    }

    std::optional<ActiveItemStackGuard> guard;
    ItemStackBase const*                visualItem = nullptr;

    if (screen._isContainerScreen()) {
        auto*       containerScreen = static_cast<ContainerScreenController*>(&screen);
        auto const& item      = containerScreen->_getVisualItemStack(collectionName, collectionIndex);

        visualItem = &item;
        if (!item.isNull()) {
            guard.emplace(&item);
        }
    }

    bool const result = origin(
        screen,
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
            auto* containerScreen = static_cast<ContainerScreenController*>(&screen);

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

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the HUD and Minecraft screen binding methods.
constexpr std::array kHooks{
    SignatureHook::bind<HudScreenControllerBindCollectionHook>(
        "HudScreenController::bind (collection)",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 98 04 00 00 48 8D AC 24 80 00 00 00 48 C7 85 10 04 00 00 FE FF FF FF 44 89 CB"_sig,
        sHudBindCollectionTarget
    ),
    SignatureHook::bind<MinecraftScreenControllerBindSingleHook>(
        "MinecraftScreenController::bind (single)",
        "55 41 57 41 56 56 57 53 48 81 EC 58 04 00 00 48 8D AC 24 80 00 00 00 48 C7 85 D0 03 00 00 FE FF FF FF 4C 89 CF"_sig,
        sScreenBindSingleTarget
    ),
    // This override tail-calls the base formatter. Detour the override so the
    // receiver always has the MinecraftScreenController layout.
    SignatureHook::bind<MinecraftScreenControllerBindCollectionHook>(
        "MinecraftScreenController::bind (collection)",
        "E9 ?? ?? ?? ?? CC CC CC CC CC CC CC CC CC CC CC 55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC A8 07 00 00"_sig,
        sScreenBindCollectionTarget
    ),
};
} // namespace

ll::Expected<> registerItemBindingHooks() { return installSignatureHooks(kHooks); }

void unregisterItemBindingHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
