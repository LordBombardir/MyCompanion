#pragma once

#include <mc/deps/minecraft_renderer/framebuilder/dragon/RenderMetadata.h>

#include <cstdint>

class BaseActorRenderContext;
class ItemStack;
class Item;
class BlockSource;
class BlockPos;
class Vec3;

namespace ItemBlockActorHelpers {
struct SpriteCalculatorRefs;
}

namespace companion::interop {

// Client 26.60.5, helper 0x598F2D0; caller 0x598C4C9. The RenderMetadata
// argument has a nontrivial by-value copy. Stack arguments at entry rsp:
// +28 calculators, +30 region, +38 position, +40 facing, +48 offset,
// +50 scale, +58 ignoreLighting, +60 lightEmission (byte), +68 multiplier.
using DisplayedCompassRenderer = void (*)(
    BaseActorRenderContext&,
    dragon::RenderMetadata,
    ItemStack const&,
    Item const&,
    ItemBlockActorHelpers::SpriteCalculatorRefs const&,
    BlockSource&,
    BlockPos const&,
    std::uint8_t,
    Vec3 const&,
    float,
    bool,
    std::uint8_t,
    float
);

} // namespace companion::interop
