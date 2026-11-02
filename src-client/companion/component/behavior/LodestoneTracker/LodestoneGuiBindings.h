#pragma once

#include "companion/component/structs/LodestoneTracker.h"

#include <optional>

class ItemStackBase;
class UIPropertyBag;
class PropertyBag;
struct ItemRendererData;

namespace companion {

class LodestoneGuiBindings final {
public:
    [[nodiscard]] static bool applyToRenderer(ItemStackBase const* item, UIPropertyBag& bag);
    static void               setRendererData(ItemRendererData& data, ItemStackBase const& item);

    [[nodiscard]] static std::optional<LodestoneTracker> read(PropertyBag const* bag);
    [[nodiscard]] static bool restore(ItemStackBase& item, std::optional<LodestoneTracker> const& tracker);
};

} // namespace companion
