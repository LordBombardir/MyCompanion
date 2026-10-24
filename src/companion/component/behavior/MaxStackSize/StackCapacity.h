#pragma once

#include "companion/component/types/MaxStackSizeComponent.h"

#include <algorithm>

namespace companion {

class StackCapacity final {
public:
    static std::optional<int> getLimit(ItemStackBase const& stack) {
        if (auto const size = MaxStackSizeComponent::get(stack)) {
            return std::clamp(*size, 1, 99);
        }

        return std::nullopt;
    }
};

} // namespace companion
