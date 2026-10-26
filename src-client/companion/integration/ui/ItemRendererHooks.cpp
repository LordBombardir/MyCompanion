#include "companion/component/behavior/EnchantmentGlintOverride/GlintBindings.h"
#include "companion/component/behavior/Profile/ProfileBindings.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/client/gui/screens/ItemRendererDataHelpers.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    InventoryItemRendererBatchTypeHook,
    ll::memory::HookPriority::Normal,
    InventoryItemRenderer,
    &InventoryItemRenderer::$getBatchType,
    UIBatchType
) {
    if (ProfileBindings::usesModel(*this)) {
        return UIBatchType::Default;
    }

    return origin();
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
    GlintBindings::updateRenderer(*this, data.mOwnerPropertyBag);

    bool const profileChanged = ProfileBindings::updateRenderer(*this, data.mOwnerPropertyBag);
    return result || profileChanged;
}

LL_AUTO_STATIC_HOOK(
    ItemRendererDataSetItemRendererBindingsHook,
    ll::memory::HookPriority::Normal,
    &ItemRendererDataHelpers::setItemRendererBindings,
    void,
    ItemRendererData&    data,
    ItemStackBase const& stack
) {
    origin(data, stack);

    GlintBindings::setRendererData(data, stack);
    ProfileBindings::setRendererData(data, stack);
}

} // namespace companion
