#pragma once

#include "companion/api/Export.h"

#include <ll/api/event/Cancellable.h>
#include <ll/api/event/Event.h>

#include <cstddef>
#include <string_view>

class CompoundTagVariant;
class ItemStackBase;

namespace companion::api {

class ComponentApplyingEvent final : public ll::event::Cancellable<ll::event::Event> {
public:
    MYCOMPANION_API
    ComponentApplyingEvent(ItemStackBase& stack, std::string_view componentId, CompoundTagVariant const& value);

    MYCOMPANION_API ~ComponentApplyingEvent() override;

    MYCOMPANION_NDAPI ItemStackBase& stack() const;

    MYCOMPANION_NDAPI std::string_view componentId() const;

    MYCOMPANION_NDAPI CompoundTagVariant const& value() const;

private:
    ItemStackBase&            mStack;
    std::string_view          mComponentId;
    CompoundTagVariant const& mValue;
};

class ComponentAppliedEvent final : public ll::event::Event {
public:
    MYCOMPANION_API
    ComponentAppliedEvent(ItemStackBase& stack, std::string_view componentId, CompoundTagVariant const& value);

    MYCOMPANION_API ~ComponentAppliedEvent() override;

    MYCOMPANION_NDAPI ItemStackBase& stack() const;

    MYCOMPANION_NDAPI std::string_view componentId() const;

    MYCOMPANION_NDAPI CompoundTagVariant const& value() const;

private:
    ItemStackBase&            mStack;
    std::string_view          mComponentId;
    CompoundTagVariant const& mValue;
};

class ComponentRemovingEvent final : public ll::event::Cancellable<ll::event::Event> {
public:
    MYCOMPANION_API ComponentRemovingEvent(ItemStackBase& stack, std::string_view componentId);

    MYCOMPANION_API ~ComponentRemovingEvent() override;

    MYCOMPANION_NDAPI ItemStackBase& stack() const;

    MYCOMPANION_NDAPI std::string_view componentId() const;

private:
    ItemStackBase&   mStack;
    std::string_view mComponentId;
};

class ComponentRemovedEvent final : public ll::event::Event {
public:
    MYCOMPANION_API ComponentRemovedEvent(ItemStackBase& stack, std::string_view componentId);

    MYCOMPANION_API ~ComponentRemovedEvent() override;

    MYCOMPANION_NDAPI ItemStackBase& stack() const;

    MYCOMPANION_NDAPI std::string_view componentId() const;

private:
    ItemStackBase&   mStack;
    std::string_view mComponentId;
};

class ComponentPatchAppliedEvent final : public ll::event::Event {
public:
    MYCOMPANION_API
    ComponentPatchAppliedEvent(ItemStackBase& stack, std::size_t appliedCount, std::size_t removedCount);

    MYCOMPANION_API ~ComponentPatchAppliedEvent() override;

    MYCOMPANION_NDAPI ItemStackBase& stack() const;

    MYCOMPANION_NDAPI std::size_t appliedCount() const;

    MYCOMPANION_NDAPI std::size_t removedCount() const;

private:
    ItemStackBase& mStack;
    std::size_t    mAppliedCount;
    std::size_t    mRemovedCount;
};

} // namespace companion::api
