#include "companion/component/behavior/Profile/ProfileDroppedShadow.h"

#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/types/ProfileComponent.h"

#include <algorithm>

namespace companion {

float ProfileDroppedShadow::radius(ItemStackBase const& item, float nativeRadius) {
    if (!ProfileBehavior::isPlayerHead(item) || !ProfileComponent::get(item)) return nativeRadius;
    return std::max(nativeRadius * 1.25f, 0.15625f);
}

} // namespace companion
