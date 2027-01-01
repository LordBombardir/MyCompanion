#pragma once

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <optional>

class BlockPos;
class BlockSource;
class ItemStackBase;

namespace companion {

class ProfilePlacementContext final {
public:
    explicit ProfilePlacementContext(ItemStackBase const& item);
    void finish(BlockSource& source, BlockPos const& position) const;

private:
    bool                              mPlayerHead;
    std::optional<CompoundTagVariant> mProfile;
};

} // namespace companion
