#include "companion/component/behavior/EnchantmentGlintOverride/GlintBindings.h"
#include "companion/component/behavior/ItemModel/ItemModelGuiBindings.h"
#include "companion/component/behavior/ItemModel/ItemModelGuiContext.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiBindings.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiContext.h"
#include "companion/component/behavior/Profile/ProfileBindings.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/client/gui/screens/ItemRendererDataHelpers.h>

namespace companion {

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
    LodestoneGuiBindings::setRendererData(data, stack);
    ItemModelGuiBindings::setRendererData(data, stack);
}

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
    auto visual = ItemModelGuiContext(*this, data, [](ItemRendererData& nativeData, ItemStackBase const& item) {
        ItemRendererDataSetItemRendererBindingsHook::origin(nativeData, item);
    });

    auto const& nativeData = visual.data();

    LodestoneGuiContext const compass(*this, nativeData.mOwnerPropertyBag);

    bool const result = origin(nativeData);

    bool changed = [&] {
        GlintBindings::updateRenderer(*this, nativeData.mOwnerPropertyBag);

        bool const profileChanged = ProfileBindings::updateRenderer(*this, nativeData.mOwnerPropertyBag);
        bool const compassChanged = compass.restore();
        bool const visualChanged  = visual.restore(*this);

        if (visualChanged) {
            GlintBindings::applyStackOverride(*this, mItemInstance.get());
            ProfileBindings::refreshRendererType(*this);
        }

        return profileChanged || compassChanged || visualChanged;
    }();

    return result || changed;
}

} // namespace companion
