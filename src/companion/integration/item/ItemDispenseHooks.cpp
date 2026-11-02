#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/Container.h>
#include <mc/world/item/ActorPlacerItem.h>
#include <mc/world/item/ArrowItem.h>
#include <mc/world/item/BoatItem.h>
#include <mc/world/item/BucketItem.h>
#include <mc/world/item/EggItem.h>
#include <mc/world/item/ExperiencePotionItem.h>
#include <mc/world/item/FireChargeItem.h>
#include <mc/world/item/FireworksItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/MinecartItem.h>
#include <mc/world/item/PotionItem.h>
#include <mc/world/item/SnowballItem.h>
#include <mc/world/item/SplashPotionItem.h>
#include <mc/world/item/TridentItem.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/TntBlock.h>

namespace companion {

// Each override is a separate native entry point. In 26.51, the lingering-potion
// implementation shares ExperiencePotionItem::dispense and is hooked only once.
#define COMPANION_HOOK_ITEM_DISPENSE(Type)                                                                             \
    LL_AUTO_TYPE_INSTANCE_HOOK(                                                                                        \
        Type##DispenseComponentsHook,                                                                                  \
        ll::memory::HookPriority::Normal,                                                                              \
        Type,                                                                                                          \
        &Type::$dispense,                                                                                              \
        bool,                                                                                                          \
        BlockSource& region,                                                                                           \
        Container&   container,                                                                                        \
        int          slot,                                                                                             \
        Vec3 const&  position,                                                                                         \
        uchar        face                                                                                              \
    ) {                                                                                                                \
        auto const& source =                                                                                           \
            slot >= 0 && slot < container.getContainerSize() ? container.getItem(slot) : ItemStack::EMPTY_ITEM();      \
        EntityDataSpawnContext entityData(                                                                             \
            source,                                                                                                    \
            nullptr,                                                                                                   \
            region.getLevel().isClientSide(),                                                                          \
            nullptr,                                                                                                   \
            EntityDataSpawnContext::ApplicationPoint::OperationComplete                                                \
        );                                                                                                             \
        bool const result = origin(region, container, slot, position, face);                                           \
        entityData.finish();                                                                                           \
        return result;                                                                                                 \
    }

COMPANION_HOOK_ITEM_DISPENSE(Item)
COMPANION_HOOK_ITEM_DISPENSE(ActorPlacerItem)
COMPANION_HOOK_ITEM_DISPENSE(ArrowItem)
COMPANION_HOOK_ITEM_DISPENSE(BoatItem)
COMPANION_HOOK_ITEM_DISPENSE(BucketItem)
COMPANION_HOOK_ITEM_DISPENSE(ComponentItem)
COMPANION_HOOK_ITEM_DISPENSE(EggItem)
COMPANION_HOOK_ITEM_DISPENSE(ExperiencePotionItem)
COMPANION_HOOK_ITEM_DISPENSE(FireChargeItem)
COMPANION_HOOK_ITEM_DISPENSE(FireworksItem)
COMPANION_HOOK_ITEM_DISPENSE(IceBombItem)
COMPANION_HOOK_ITEM_DISPENSE(MinecartItem)
COMPANION_HOOK_ITEM_DISPENSE(PotionItem)
COMPANION_HOOK_ITEM_DISPENSE(SnowballItem)
COMPANION_HOOK_ITEM_DISPENSE(SplashPotionItem)
COMPANION_HOOK_ITEM_DISPENSE(TridentItem)
COMPANION_HOOK_ITEM_DISPENSE(TntBlock)

#undef COMPANION_HOOK_ITEM_DISPENSE

} // namespace companion
