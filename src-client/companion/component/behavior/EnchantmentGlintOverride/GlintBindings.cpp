#include "companion/component/behavior/EnchantmentGlintOverride/GlintBindings.h"

#include "companion/component/types/EnchantmentGlintOverrideComponent.h"

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/deps/core/string/StringHash.h>
#include <mc/deps/core/utility/PropertyBag.h>
#include <mc/deps/json/Value.h>
#include <mc/world/item/ItemStackBase.h>
#include <string>

namespace companion {

void GlintBindings::applyStackOverride(InventoryItemRenderer& renderer, ItemStackBase const& stack) {
    if (auto glint = EnchantmentGlintOverrideComponent::get(stack)) renderer.mIsEnchanted = *glint;
}

void GlintBindings::updateRenderer(InventoryItemRenderer& renderer, PropertyBag const* bag) {
    if (!bag) {
        return;
    }

    auto const& json = bag->mJsonValue.get();

    std::optional<bool> glint;
    if (json.isMember("#companion_glint")) {
        glint = json["#companion_glint"].asBool(false);
    } else if (json.isMember("#banner_colors")) {
        auto const colors = json["#banner_colors"].asString("");
        if (colors == "companion:no_glint") {
            glint = false;
        } else if (colors == "companion:glint") {
            glint = true;
        }
    }

    if (glint) {
        renderer.mIsEnchanted = *glint;
    }
}

void GlintBindings::setRendererData(ItemRendererData& data, ItemStackBase const& stack) {
    if (auto glint = EnchantmentGlintOverrideComponent::get(stack)) {
        data.itemIdAux    = *glint ? (data.itemIdAux | 0x8000) : (data.itemIdAux & ~0x8000);
        data.bannerColors = *glint ? "companion:glint" : "companion:no_glint";
    }
}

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
