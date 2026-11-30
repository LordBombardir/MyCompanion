#include "companion/component/behavior/LodestoneTracker/LodestoneTargetResolver.h"

#include "companion/component/util/Identifier.h"
#include "companion/interop/NativeMember.h"

#include <ll/api/memory/Signature.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/ChunkBlockPos.h>
#include <mc/world/level/ChunkPos.h>
#include <mc/world/level/DimensionManager.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/Block.h>
#include <mc/world/level/chunk/ChunkSource.h>
#include <mc/world/level/chunk/LevelChunk.h>
#include <mc/world/level/dimension/Dimension.h>
#include <mc/world/level/dimension/VanillaDimensions.h>

namespace companion {

std::optional<DimensionType>
LodestoneTargetResolver::resolveDimension(Level const& level, std::string_view identifier) {
    return resolveDimension(level.getDimensionManager(), identifier);
}

std::optional<DimensionType>
LodestoneTargetResolver::resolveDimension(DimensionManager const& manager, std::string_view identifier) {
    if (!Identifier::isValid(identifier)) return std::nullopt;

    std::string name(identifier);
    if (name.find(':') == std::string::npos) name.insert(0, "minecraft:");
    if (name == "minecraft:overworld") return VanillaDimensions::Overworld();
    if (name == "minecraft:nether" || name == "minecraft:the_nether") return VanillaDimensions::Nether();
    if (name == "minecraft:the_end" || name == "minecraft:end") return VanillaDimensions::TheEnd();
    if (auto id = manager.tryGetDimensionType(name)) return id;
    if (name.starts_with("minecraft:")) return manager.tryGetDimensionType(std::string_view(name).substr(10));
    return std::nullopt;
}

std::optional<std::string> LodestoneTargetResolver::dimensionIdentifier(Level const& level, DimensionType dimension) {
    if (static_cast<int>(dimension) == static_cast<int>(VanillaDimensions::Overworld())) return "minecraft:overworld";
    if (static_cast<int>(dimension) == static_cast<int>(VanillaDimensions::Nether())) return "minecraft:nether";
    if (static_cast<int>(dimension) == static_cast<int>(VanillaDimensions::TheEnd())) return "minecraft:the_end";

    using namespace ll::memory_literals;
    using GetIdentifier = std::string (DimensionManager::*)(DimensionType) const;
    // TODO: Request MCAPI for DimensionManager::getDimensionIdentifier.
    static void* const entry =
        "55 41 56 56 57 53 48 81 EC B0 00 00 00 48 8D AC 24 80 00 00 00 66 44 0F 7F 4D 20 66 44 0F 7F 45 10"_sig
            .resolve();
    if (!entry) return std::nullopt;

    auto name = (level.getDimensionManager().*nativeMember<GetIdentifier>(entry))(dimension);
    if (!Identifier::isValid(name)) return std::nullopt;
    if (name.find(':') == std::string::npos) name.insert(0, "minecraft:");
    return name;
}

LodestoneTargetState LodestoneTargetResolver::query(Level& level, LodestoneTracker::Target const& target) {
    if (level.isClientSide()) return LodestoneTargetState::Unavailable;

    auto const id = resolveDimension(level, target.mDimension);
    if (!id) return LodestoneTargetState::Unavailable;

    auto dimension = level.getDimension(*id).lock();
    if (!dimension) return LodestoneTargetState::Unavailable;

    BlockPos const position(target.mPos[0], target.mPos[1], target.mPos[2]);
    // Keep the chunk pinned while reading it. getAvailableChunk rejects chunks
    // that are missing or still being generated/loaded.
    auto& region = dimension->getBlockSourceFromMainChunkSource();
    auto  chunk  = region.getChunkSource().getAvailableChunk(ChunkPos(position));
    if (!chunk) return LodestoneTargetState::Unavailable;

    if (position.y < region.getMinHeight() || position.y >= region.getMaxHeight()) return LodestoneTargetState::Missing;

    auto const& block = chunk->getBlock(ChunkBlockPos(position, region.getMinHeight()));
    return block.getTypeName() == "minecraft:lodestone" ? LodestoneTargetState::Present : LodestoneTargetState::Missing;
}

} // namespace companion
