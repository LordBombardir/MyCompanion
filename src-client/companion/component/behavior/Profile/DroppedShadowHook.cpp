#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/types/ProfileComponent.h"

#include <algorithm>

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorType.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileDroppedShadowHook,
    ll::memory::HookPriority::Normal,
    Actor,
    &Actor::$getShadowRadius,
    float
) {
    float const radius = origin();
    if (!isType(ActorType::ItemEntity)) {
        return radius;
    }

    Actor const& actor = *this;

    auto const& stack = static_cast<ItemActor const&>(actor).mItem.get();
    if (!ProfileBehavior::isPlayerHead(stack) || !ProfileComponent::get(stack)) {
        return radius;
    }

    return std::max(radius * 1.25f, 0.15625f);
}

} // namespace companion
