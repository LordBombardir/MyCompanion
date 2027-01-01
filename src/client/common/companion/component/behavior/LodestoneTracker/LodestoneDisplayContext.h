#pragma once

#include <cstdint>
#include <optional>

class ItemStackBase;
class BlockSource;
class BlockPos;
class ItemActor;

namespace companion {

class LodestoneDisplayContext final {
public:
    LodestoneDisplayContext(
        ItemStackBase const& item,
        BlockSource const&   region,
        BlockPos const&      position,
        std::uint8_t         facing
    );
    LodestoneDisplayContext(ItemActor& actor, float frameAlpha);
    ~LodestoneDisplayContext();

    LodestoneDisplayContext(LodestoneDisplayContext const&)            = delete;
    LodestoneDisplayContext& operator=(LodestoneDisplayContext const&) = delete;

    [[nodiscard]] static std::optional<int> frame(ItemStackBase const& item);

private:
    ItemStackBase const*     mItem;
    std::optional<int>       mFrame;
    LodestoneDisplayContext* mPrevious;

    static thread_local LodestoneDisplayContext* mCurrent;
};

} // namespace companion
