#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ArrowItem.h>
#include <mc/world/item/EggItem.h>
#include <mc/world/item/ExperiencePotionItem.h>
#include <mc/world/item/FireChargeItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/LingeringPotionItem.h>
#include <mc/world/item/SnowballItem.h>
#include <mc/world/item/SplashPotionItem.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>

namespace companion {

// In particular, arrows use the ammunition stack rather than the shooter's bow.
// Attribution, velocity and ammunition effects are assigned by the native path
// before applying the component to its returned, initialized projectile.
#define COMPANION_HOOK_ITEM_PROJECTILE(Type)                                                                           \
    LL_AUTO_TYPE_INSTANCE_HOOK(                                                                                        \
        Type##ProjectileComponentsHook,                                                                                \
        ll::memory::HookPriority::Normal,                                                                              \
        Type,                                                                                                          \
        &Type::$createProjectileActor,                                                                                 \
        Actor*,                                                                                                        \
        BlockSource&     region,                                                                                       \
        ItemStack const& stack,                                                                                        \
        Vec3 const&      position,                                                                                     \
        Vec3 const&      direction                                                                                     \
    ) {                                                                                                                \
        EntityDataSpawnContext entityData(                                                                             \
            stack,                                                                                                     \
            nullptr,                                                                                                   \
            region.getLevel().isClientSide(),                                                                          \
            nullptr,                                                                                                   \
            EntityDataSpawnContext::ApplicationPoint::OperationComplete                                                \
        );                                                                                                             \
        auto* actor = origin(region, stack, position, direction);                                                      \
        entityData.finish(actor);                                                                                      \
        return actor;                                                                                                  \
    }

COMPANION_HOOK_ITEM_PROJECTILE(ArrowItem)
COMPANION_HOOK_ITEM_PROJECTILE(ComponentItem)
COMPANION_HOOK_ITEM_PROJECTILE(EggItem)
COMPANION_HOOK_ITEM_PROJECTILE(ExperiencePotionItem)
COMPANION_HOOK_ITEM_PROJECTILE(FireChargeItem)
COMPANION_HOOK_ITEM_PROJECTILE(IceBombItem)
COMPANION_HOOK_ITEM_PROJECTILE(LingeringPotionItem)
COMPANION_HOOK_ITEM_PROJECTILE(SnowballItem)
COMPANION_HOOK_ITEM_PROJECTILE(SplashPotionItem)

#undef COMPANION_HOOK_ITEM_PROJECTILE

} // namespace companion
