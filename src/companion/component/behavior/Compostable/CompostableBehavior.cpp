#include "companion/component/behavior/Compostable/CompostableBehavior.h"

#include "companion/component/types/CompostableComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/util/Random.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/Block.h>
#include <mc/world/level/block/states/BlockStateVariant.h>

namespace companion {
namespace {
constexpr auto kComposterFillLevel = HashedString::computeHash("composter_fill_level");
}

std::optional<int> CompostableBehavior::addItems(
    ItemStack const&      item,
    int                   amount,
    BlockSource&          region,
    Block const&          block,
    BlockPos const&       pos,
    NativeAddItems const& native
) {
    auto const component = CompostableComponent::get(item);
    if (!component) return std::nullopt;

    if (item.isNull() || amount <= 0 || amount > item.mCount || block.getTypeName() != "minecraft:composter") return 0;

    int consumed = 0;
    while (consumed < amount) {
        auto const& current = region.getBlock(pos);
        if (current.getTypeName() != "minecraft:composter") break;

        auto const level = current.getState<int>(kComposterFillLevel);
        if (!level || *level < 0 || *level >= 7) break;

        int const roll   = component->usesRandom(*level) ? region.getLevel().getRandom().nextInt(100) : 0;
        int const layers = component->resolveLayers(*level, roll);

        // Native addItems advances one layer per successful virtual insertion. A local copy
        // supplies those layers; only the returned logical item count is removed by the caller.
        // Zero insertions emit the native failure sound without its guaranteed first layer.
        if (layers == 0) {
            native(item, 0, region, current, pos);
        } else {
            ItemStack prototype(item);
            prototype.mCount = static_cast<unsigned char>(layers);

            if (native(prototype, layers, region, current, pos) <= 0) break;
        }

        ++consumed;
    }

    return consumed;
}

} // namespace companion
