#pragma once

#include <string>

class ItemStackBase;
class UIPropertyBag;
class PropertyBag;
class InventoryItemRenderer;
struct ItemRendererData;

namespace companion {

class ItemModelGuiBindings final {
public:
    static bool applyToRenderer(ItemStackBase const* stack, UIPropertyBag& bag);
    static void setRendererData(ItemRendererData& data, ItemStackBase const& stack);

    [[nodiscard]] static std::string read(PropertyBag const* bag);
    [[nodiscard]] static bool        hasPayload(PropertyBag const* bag);
    [[nodiscard]] static bool        ownsCarrier(std::string const& value);
    [[nodiscard]] static bool        usesModel(InventoryItemRenderer const& renderer);
};

} // namespace companion
