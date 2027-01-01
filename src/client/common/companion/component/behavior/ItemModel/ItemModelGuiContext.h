#pragma once

#include "companion/component/behavior/ItemModel/ItemModelProjection.h"

#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/deps/core/utility/PropertyBag.h>

struct ItemRendererData;

namespace companion {

class ItemModelGuiContext final {
public:
    using NativeBindings = void (*)(ItemRendererData&, ItemStackBase const&);

    ItemModelGuiContext(
        InventoryItemRenderer&                   renderer,
        InventoryItemRenderer::UpdateData const& data,
        NativeBindings                           nativeBindings
    );
    [[nodiscard]] InventoryItemRenderer::UpdateData const& data() const { return mData; }
    // Native update owns icon/texture/type construction. Afterwards restore the
    // original NBT on its renderer-only stack so Molang sees per-stack values.
    [[nodiscard]] bool restore(InventoryItemRenderer& renderer) const;

private:
    InventoryItemRenderer::UpdateData    mData;
    std::optional<PropertyBag>           mBag;
    std::optional<ItemStack>             mOriginal;
    std::unique_ptr<ItemModelProjection> mProjection;
    std::string                          mCarrier;
};

} // namespace companion
