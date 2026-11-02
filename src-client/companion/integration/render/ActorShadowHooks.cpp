#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/Profile/ProfileDroppedShadow.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorType.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemComponentsShadowHook,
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
    auto const&  stack = static_cast<ItemActor const&>(actor).mItem.get();

    ItemModelProjection const model(stack);
    return ProfileDroppedShadow::radius(model.stack(stack), radius);
}

} // namespace companion
