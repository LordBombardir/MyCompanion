#pragma once

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <optional>

class BlockPos;
class BlockSource;
class ItemStackBase;

namespace companion {

class LockPlacementContext final {
public:
    explicit LockPlacementContext(ItemStackBase const& item);
    void finish(BlockSource& source, BlockPos const& position) const;

private:
    std::optional<CompoundTagVariant> mLock;
};

} // namespace companion
