#include "companion/component/ComponentPatch.h"

#include "companion/api/Events.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/core/ComponentEventDispatch.h"

#include <ll/api/event/EventBus.h>

#include <fmt/format.h>

#include <cstddef>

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
            result.mChanges.push_back({std::string{component->getId()}, std::nullopt});
            continue;
        }

        auto normalized = component->normalize(rawValue);
        if (!normalized) {
            return ll::makeStringError(
                fmt::format(
                    "Invalid component {}: {}",
                    formatComponentDisplayId(component->getId()),
                    normalized.error().message()
                )
            );
        }

        result.mChanges.push_back({std::string{component->getId()}, std::move(*normalized)});
    }

    return result;
}

void ComponentPatch::applyTo(ItemStackBase& stack) const {
    auto const& registry     = ComponentRegistry::getInstance();
    std::size_t appliedCount = 0;
    std::size_t removedCount = 0;

    for (auto const& [id, value] : mChanges) {
        auto const* component = registry.find(id);
        if (!component) {
            continue;
        }

        if (value) {
            if (applyComponentWithEvents(stack, *component, *value)) {
                ++appliedCount;
            }
        } else if (removeComponentWithEvents(stack, *component)) {
            ++removedCount;
        }
    }

    if (appliedCount > 0 || removedCount > 0) {
        auto& bus = ll::event::EventBus::getInstance();
        if (bus.getListenerCount<api::ComponentPatchAppliedEvent>() > 0) {
            api::ComponentPatchAppliedEvent event(stack, appliedCount, removedCount);
            bus.publish(event);
        }
    }
}

} // namespace companion
