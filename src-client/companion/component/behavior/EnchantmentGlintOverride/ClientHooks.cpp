#include "companion/component/types/EnchantmentGlintOverrideComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/client/gui/screens/ItemRendererDataHelpers.h>
#include <mc/deps/core/utility/PropertyBag.h>
#include <mc/deps/json/Value.h>
#include <mc/world/item/ItemStackBase.h>
#include <optional>

namespace companion {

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

} // namespace companion
