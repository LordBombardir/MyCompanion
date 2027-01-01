#pragma once

class ItemStackBase;

namespace companion {

class ProfileDroppedShadow final {
public:
    [[nodiscard]] static float radius(ItemStackBase const& item, float nativeRadius);
};

} // namespace companion
