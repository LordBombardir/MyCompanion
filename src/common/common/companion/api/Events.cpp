#include "companion/api/Events.h"

namespace companion::api {

ComponentApplyingEvent::ComponentApplyingEvent(
    ItemStackBase&            stack,
    std::string_view          componentId,
    CompoundTagVariant const& value
)
: mStack(stack),
  mComponentId(componentId),
  mValue(value) {}

ComponentApplyingEvent::~ComponentApplyingEvent() = default;

ItemStackBase& ComponentApplyingEvent::stack() const { return mStack; }

std::string_view ComponentApplyingEvent::componentId() const { return mComponentId; }

CompoundTagVariant const& ComponentApplyingEvent::value() const { return mValue; }

ComponentAppliedEvent::ComponentAppliedEvent(
    ItemStackBase&            stack,
    std::string_view          componentId,
    CompoundTagVariant const& value
)
: mStack(stack),
  mComponentId(componentId),
  mValue(value) {}

ComponentAppliedEvent::~ComponentAppliedEvent() = default;

ItemStackBase& ComponentAppliedEvent::stack() const { return mStack; }

std::string_view ComponentAppliedEvent::componentId() const { return mComponentId; }

CompoundTagVariant const& ComponentAppliedEvent::value() const { return mValue; }

ComponentRemovingEvent::ComponentRemovingEvent(ItemStackBase& stack, std::string_view componentId)
: mStack(stack),
  mComponentId(componentId) {}

ComponentRemovingEvent::~ComponentRemovingEvent() = default;

ItemStackBase& ComponentRemovingEvent::stack() const { return mStack; }

std::string_view ComponentRemovingEvent::componentId() const { return mComponentId; }

ComponentRemovedEvent::ComponentRemovedEvent(ItemStackBase& stack, std::string_view componentId)
: mStack(stack),
  mComponentId(componentId) {}

ComponentRemovedEvent::~ComponentRemovedEvent() = default;

ItemStackBase& ComponentRemovedEvent::stack() const { return mStack; }

std::string_view ComponentRemovedEvent::componentId() const { return mComponentId; }

ComponentPatchAppliedEvent::ComponentPatchAppliedEvent(
    ItemStackBase& stack,
    std::size_t    appliedCount,
    std::size_t    removedCount
)
: mStack(stack),
  mAppliedCount(appliedCount),
  mRemovedCount(removedCount) {}

ComponentPatchAppliedEvent::~ComponentPatchAppliedEvent() = default;

ItemStackBase& ComponentPatchAppliedEvent::stack() const { return mStack; }

std::size_t ComponentPatchAppliedEvent::appliedCount() const { return mAppliedCount; }

std::size_t ComponentPatchAppliedEvent::removedCount() const { return mRemovedCount; }

} // namespace companion::api
