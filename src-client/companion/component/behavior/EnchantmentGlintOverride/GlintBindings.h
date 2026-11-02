#pragma once

#include <string>

class ItemStackBase;
class LocalPlayer;
class UIPropertyBag;
class InventoryItemRenderer;
class PropertyBag;
struct ItemRendererData;

namespace companion {

class GlintBindings final {
public:
    static void updateRenderer(InventoryItemRenderer& renderer, PropertyBag const* bag);
    static void applyStackOverride(InventoryItemRenderer& renderer, ItemStackBase const& stack);

    static void setRendererData(ItemRendererData& data, ItemStackBase const& stack);

    static void applyCollection(
        ItemStackBase const* stack,
        std::string const&   bindingName,
        unsigned int         bindingNameHash,
        std::string const&   bindingNameOverride,
        UIPropertyBag&       bag
    );
    static void applyCursor(
        ItemStackBase const* cursorStack,
        std::string const&   bindingName,
        unsigned int         bindingNameHash,
        std::string const&   bindingNameOverride,
        UIPropertyBag&       bag
    );
};

} // namespace companion
