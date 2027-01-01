#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace companion {

struct ItemPredicate {
    struct CountRange {
        int mMin = 0;
        int mMax = std::numeric_limits<int>::max();
    };

    // An absent selector accepts any item; an explicitly empty list accepts none.
    std::optional<std::vector<std::string>> mItems;
    std::optional<std::string>              mItemTag;
    std::optional<CountRange>               mCount;
    CompoundTag                             mComponents;
    std::optional<CompoundTag>              mCustomData;

    MYCOMPANION_NDAPI static ll::Expected<ItemPredicate>
                                  parse(CompoundTagVariant const& raw, bool normalizeComponents = true);
    MYCOMPANION_NDAPI CompoundTag toNbt() const;
};

} // namespace companion
