#include "companion/component/behavior/EnchantmentGlintOverride/GlintBindings.h"
#include "companion/component/types/EnchantmentGlintOverrideComponent.h"

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/deps/core/string/StringHash.h>
#include <mc/deps/json/Value.h>
#include <mc/world/item/ItemStackBase.h>
#include <string>

namespace companion {

void GlintBindings::applyCollection(
    ItemStackBase const* stack,
    std::string const&   bindingName,
    uint                 bindingNameHash,
    std::string const&   bindingNameOverride,
    UIPropertyBag&       bag
) {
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
}

void GlintBindings::applyCursor(
    ItemStackBase const* cursorStack,
    std::string const&   bindingName,
    uint                 bindingNameHash,
    std::string const&   bindingNameOverride,
    UIPropertyBag&       bag
) {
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
}

} // namespace companion
