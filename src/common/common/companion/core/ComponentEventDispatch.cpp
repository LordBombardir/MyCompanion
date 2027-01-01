#include "companion/core/ComponentEventDispatch.h"

#include "companion/api/Events.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/component/ItemComponent.h"

#include <ll/api/event/EventBus.h>

#include <fmt/format.h>

#include <string>

namespace companion {

std::string formatComponentDisplayId(std::string_view id) {
    if (id.find(':') != std::string_view::npos) {
        return std::string{id};
    }

    return fmt::format("minecraft:{}", id);
}

bool applyComponentWithEvents(ItemStackBase& stack, ItemComponent const& component, CompoundTagVariant const& value) {
    auto&             bus = ll::event::EventBus::getInstance();
    std::string const id{component.getId()};

    if (bus.getListenerCount<api::ComponentApplyingEvent>() > 0) {
        api::ComponentApplyingEvent event(stack, id, value);
        bus.publish(event);
        if (event.isCancelled()) {
            return false;
        }

        auto const* active = ComponentRegistry::getInstance().find(id);
        if (!active) {
            return false;
        }

        active->apply(stack, value);
    } else {
        component.apply(stack, value);
    }

    if (bus.getListenerCount<api::ComponentAppliedEvent>() > 0) {
        api::ComponentAppliedEvent event(stack, id, value);
        bus.publish(event);
    }

    return true;
}

bool removeComponentWithEvents(ItemStackBase& stack, ItemComponent const& component) {
    auto&             bus = ll::event::EventBus::getInstance();
    std::string const id{component.getId()};

    if (bus.getListenerCount<api::ComponentRemovingEvent>() > 0) {
        api::ComponentRemovingEvent event(stack, id);
        bus.publish(event);
        if (event.isCancelled()) {
            return false;
        }

        auto const* active = ComponentRegistry::getInstance().find(id);
        if (!active) {
            return false;
        }

        active->remove(stack);
    } else {
        component.remove(stack);
    }

    if (bus.getListenerCount<api::ComponentRemovedEvent>() > 0) {
        api::ComponentRemovedEvent event(stack, id);
        bus.publish(event);
    }

    return true;
}

} // namespace companion
