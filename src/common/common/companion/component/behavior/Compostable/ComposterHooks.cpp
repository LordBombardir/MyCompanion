#include "companion/component/behavior/Compostable/CompostableBehavior.h"
#include "companion/component/types/CompostableComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/block/ComposterBlock.h>

namespace companion {

using ComposterAddItemsFn = int (*)(ItemStack const&, int, BlockSource&, Block const&, BlockPos const&);

LL_AUTO_TYPE_STATIC_HOOK(
    CompostableFillChanceHook,
    ll::memory::HookPriority::Normal,
    ComposterBlock,
    &ComposterBlock::getFillChance,
    schar,
    ItemStackBase const& item
) {
    return CompostableComponent::get(item) ? 100 : origin(item);
}

LL_AUTO_TYPE_STATIC_HOOK(
    CompostableAddItemsHook,
    ll::memory::HookPriority::Normal,
    ComposterBlock,
    static_cast<ComposterAddItemsFn>(&ComposterBlock::addItems),
    int,
    ItemStack const& item,
    int              amount,
    BlockSource&     region,
    Block const&     block,
    BlockPos const&  pos
) {
    auto const result = CompostableBehavior::addItems(
        item,
        amount,
        region,
        block,
        pos,
        [](auto const& stack, int count, auto& source, auto const& state, auto const& position) {
            return origin(stack, count, source, state, position);
        }
    );

    return result ? *result : origin(item, amount, region, block, pos);
}

} // namespace companion
