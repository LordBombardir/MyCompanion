#include "companion/component/ComponentPatch.h"

#include "companion/component/ComponentRegistry.h"

#include <fmt/format.h>

namespace companion {

ll::Expected<ComponentPatch> ComponentPatch::parse(CompoundTag const& patch) {
    auto const& registry = ComponentRegistry::getInstance();

    ComponentPatch result;
    result.mChanges.reserve(patch.mTags.size());

    for (auto const& [key, rawValue] : patch.mTags) {
        std::string_view id = key;

        bool const remove = id.starts_with('!');
        if (remove) {
            id.remove_prefix(1);
        }

        auto const* component = registry.find(id);
        if (!component) {
            return ll::makeStringError(fmt::format("Unknown component: {}", id));
        }

        if (remove) {
            result.mChanges.push_back({component, std::nullopt});
            continue;
        }

        auto normalized = component->normalize(rawValue);
        if (!normalized) {
            return ll::makeStringError(
                fmt::format("Invalid component minecraft:{}: {}", component->getId(), normalized.error().message())
            );
        }

        result.mChanges.push_back({component, std::move(*normalized)});
    }

    return result;
}

void ComponentPatch::applyTo(ItemStackBase& stack) const {
    for (auto const& [component, value] : mChanges) {
        if (value) {
            component->apply(stack, *value);
        } else {
            component->remove(stack);
        }
    }
}

} // namespace companion
