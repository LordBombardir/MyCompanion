#pragma once

#include <functional>
#include <ll/api/Expected.h>
#include <optional>

class Block;
class BlockPos;
class BlockSource;
class ItemStack;

namespace companion {

ll::Expected<> registerCompostableHooks();
void           unregisterCompostableHooks();

class CompostableBehavior final {
public:
    using NativeAddItems = std::function<int(ItemStack const&, int, BlockSource&, Block const&, BlockPos const&)>;

    [[nodiscard]] static std::optional<int> addItems(
        ItemStack const&      item,
        int                   amount,
        BlockSource&          region,
        Block const&          block,
        BlockPos const&       pos,
        NativeAddItems const& native
    );
};

} // namespace companion
