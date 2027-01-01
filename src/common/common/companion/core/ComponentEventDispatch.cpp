#include "companion/core/ComponentEventDispatch.h"

#include "companion/api/Events.h"
#include "companion/component/ItemComponent.h"

#include <ll/api/event/EventBus.h>

#include <fmt/format.h>

namespace companion {

std::string formatComponentDisplayId(std::string_view id) {
    if (id.find(':') != std::string_view::npos) {
        return std::string{id};
    }

    return fmt::format("minecraft:{}", id);
}

bool applyComponentWithEvents(ItemStackBase& stack, ItemComponent const& component, CompoundTagVariant const& value) {
    auto&                  bus                 = ll::event::EventBus::getInstance();
    bool const             hasApplyingListener = bus.getListenerCount<api::ComponentApplyingEvent>() > 0;
    bool const             hasAppliedListener  = bus.getListenerCount<api::ComponentAppliedEvent>() > 0;
    std::string_view const id                  = component.getId();

    if (hasApplyingListener) {
        api::ComponentApplyingEvent event(stack, id, value);
        bus.publish(event);
        if (event.isCancelled()) {
            return false;
        }
    }

    component.apply(stack, value);

    if (hasAppliedListener) {
        api::ComponentAppliedEvent event(stack, id, value);
        bus.publish(event);
    }

    return true;
}

bool removeComponentWithEvents(ItemStackBase& stack, ItemComponent const& component) {
    auto&                  bus                 = ll::event::EventBus::getInstance();
    bool const             hasRemovingListener = bus.getListenerCount<api::ComponentRemovingEvent>() > 0;
    bool const             hasRemovedListener  = bus.getListenerCount<api::ComponentRemovedEvent>() > 0;
    std::string_view const id                  = component.getId();

    if (hasRemovingListener) {
        api::ComponentRemovingEvent event(stack, id);
        bus.publish(event);
        if (event.isCancelled()) {
            return false;
        }
    }

    component.remove(stack);

    if (hasRemovedListener) {
        api::ComponentRemovedEvent event(stack, id);
        bus.publish(event);
    }

    return true;
}

} // namespace companion
