#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"
#include "companion/component/types/ProfileComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/IBlockSource.h>
#include <mc/world/level/block/BlockType.h>
#include <mc/world/level/block/ResourceDrops.h>
#include <mc/world/level/block/ResourceDropsContext.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfilePickBlockHook,
    ll::memory::HookPriority::Normal,
    BlockType,
    &BlockType::$asItemInstance,
    ItemInstance,
    Block const&      block,
    BlockActor const* actor
) {
    auto result = origin(block, actor);
    if (ProfileBehavior::isPlayerHead(result)) {
        if (auto profile = ProfileBlockData::get(actor)) {
            ComponentStorage::set(result, ProfileComponent::kId, std::move(*profile));
        }
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileBlockDropsHook,
    ll::memory::HookPriority::Normal,
    BlockType,
    &BlockType::getResourceDrops,
    ResourceDrops,
    Block const&                block,
    IRandom&                    random,
    ResourceDropsContext const& context
) {
    auto profile = ProfileBlockData::get(context.mBlockSource.getBlockEntity(context.mBlockPos.get()));
    auto result  = origin(block, random, context);
    if (profile) {
        for (auto& item : result.mItems.get()) {
            if (ProfileBehavior::isPlayerHead(item)) {
                ComponentStorage::set(item, ProfileComponent::kId, *profile);
            }
        }
    }

    return result;
}

} // namespace companion
