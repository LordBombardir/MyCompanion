#pragma once

#include <string>
#include <string_view>

class CompoundTagVariant;
class ItemStackBase;

namespace companion {

class ItemComponent;

[[nodiscard]] std::string formatComponentDisplayId(std::string_view id);

bool applyComponentWithEvents(ItemStackBase& stack, ItemComponent const& component, CompoundTagVariant const& value);

bool removeComponentWithEvents(ItemStackBase& stack, ItemComponent const& component);

} // namespace companion
