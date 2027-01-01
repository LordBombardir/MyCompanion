#pragma once

#include "companion/api/Export.h"
#include "companion/component/ItemComponent.h"

#include <optional>
#include <string>
#include <vector>

namespace companion {

// A validated set of component changes: keys are component ids ("minecraft:rarity" or "rarity"),
// a "!id" key removes the component.
class ComponentPatch final {
public:
    // Validates every entry; nothing is applied if any entry is invalid.
    MYCOMPANION_NDAPI static ll::Expected<ComponentPatch> parse(CompoundTag const& patch);

    MYCOMPANION_API void applyTo(ItemStackBase& stack) const;

    [[nodiscard]] bool empty() const noexcept { return mChanges.empty(); }

private:
    struct Change {
        std::string                       id;
        std::optional<CompoundTagVariant> value; // std::nullopt => remove
    };

    std::vector<Change> mChanges;
};

} // namespace companion
