#include "companion/component/behavior/MaxStackSize/StackCountBindings.h"

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/deps/core/string/StringHash.h>
#include <mc/deps/json/Value.h>
#include <mc/world/SimpleContainer.h>
#include <mc/world/actor/player/PlayerUISlot.h>
#include <mc/world/item/ItemGroup.h>
#include <mc/world/item/ItemStackBase.h>
#include <string>

namespace companion {

void StackCountBindings::applyCollection(
    ItemStackBase const* stack,
    std::string const&   bindingName,
    uint                 bindingNameHash,
    std::string const&   bindingNameOverride,
    UIPropertyBag&       bag
) {
    if (bindingNameHash == StringHash("#inventory_stack_count") || bindingNameHash == 0x3de8e445u
        || bindingNameHash == StringHash("#item_stack_count") || bindingNameHash == 0xd65cac6eu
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
}

void StackCountBindings::applyCursor(
    LocalPlayer*         localPlayer,
    ItemStackBase const* cursorStack,
    std::string const&   bindingName,
    uint                 bindingNameHash,
    std::string const&   bindingNameOverride,
    UIPropertyBag&       bag
) {
    if (bindingNameHash == StringHash("#inventory_selected_item_stack_count") || bindingNameHash == 0x57c18d4fu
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
}

} // namespace companion
