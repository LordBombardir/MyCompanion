#pragma once

#include <string>

class ItemStackBase;
class UIPropertyBag;
class InventoryItemRenderer;
class PropertyBag;
struct ItemRendererData;

namespace companion {

class ProfileBindings final {
public:
    static bool apply(ItemStackBase const* stack, UIPropertyBag& bag);
    static bool applyToRenderer(ItemStackBase const* stack, UIPropertyBag& bag);

    static void setRendererData(ItemRendererData& data, ItemStackBase const& stack);

    static bool updateRenderer(InventoryItemRenderer& renderer, PropertyBag const* bag);

    static bool usesModel(InventoryItemRenderer const& renderer);
    static void refreshRendererType(InventoryItemRenderer& renderer);
};

} // namespace companion
