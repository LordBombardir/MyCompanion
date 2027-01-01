#pragma once

#include "companion/runtime/context/RenderItemContext.h"

#include <mc/world/item/ItemStack.h>

#include <optional>

namespace companion {

// Owns a disposable native stack for presentation. Original item/NBT/count and
// network stack IDs remain untouched; nested render calls retain their source.
class ItemModelProjection final {
public:
    explicit ItemModelProjection(ItemStackBase const& original);

    ItemModelProjection(ItemModelProjection const&)            = delete;
    ItemModelProjection& operator=(ItemModelProjection const&) = delete;

    [[nodiscard]] ItemStack const&     stack(ItemStack const& original) const;
    [[nodiscard]] ItemStackBase const& base(ItemStackBase const& original) const;
    [[nodiscard]] bool                 changed() const { return mProjected.has_value(); }
    [[nodiscard]] bool                 missing() const { return mMissing; }

private:
    std::optional<ItemStack>         mProjected;
    bool                             mMissing = false;
    std::optional<RenderItemContext> mContext;
};

} // namespace companion
