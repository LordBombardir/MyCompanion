#pragma once

#include "companion/component/structs/LodestoneTracker.h"

#include <optional>

class InventoryItemRenderer;
class PropertyBag;
class ItemStackBase;

namespace companion {

// The native update recreates this exact member stack before asking for a
// frame. Its current bag is authoritative even while old component NBT remains.
class LodestoneGuiContext final {
public:
    LodestoneGuiContext(InventoryItemRenderer& renderer, PropertyBag const* bag);
    ~LodestoneGuiContext();

    LodestoneGuiContext(LodestoneGuiContext const&)            = delete;
    LodestoneGuiContext& operator=(LodestoneGuiContext const&) = delete;

    [[nodiscard]] static bool                            appliesTo(ItemStackBase const& item);
    [[nodiscard]] static std::optional<LodestoneTracker> tracker(ItemStackBase const& item);
    [[nodiscard]] bool                                   restore() const;

private:
    ItemStackBase*                  mItem;
    std::optional<LodestoneTracker> mTracker;
    bool                            mActive;
    LodestoneGuiContext*            mPrevious;

    static thread_local LodestoneGuiContext* mCurrent;
};

} // namespace companion
