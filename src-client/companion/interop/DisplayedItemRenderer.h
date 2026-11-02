#pragma once

#include <mc/world/item/ItemStack.h>
#include <mc/world/level/BlockPos.h>

#include <cstdint>

class Actor;
class BaseActorRenderContext;
class BlockSource;

namespace ItemBlockActorHelpers {
struct SpriteCalculatorRefs;
}

namespace companion::interop {

// Client26.51.1, shared frame/shelf renderer 0x5597650. Both callers
// (0x55A4EA6 and 0x55CD3AE) build this temporary on their own stack.
// Offsets: context00, region08, position10, item20 (98 bytes), entityB8,
// idC0, alphaC8, typeCC, ignoreLightingD0; native size/alignment D8/8.
// References are borrowed; ItemStack has its normal native copy/destructor.
struct DisplayedItemRenderInput {
    BaseActorRenderContext& mContext;
    BlockSource&            mRegion;
    BlockPos                mPosition;
    ItemStack               mItem;
    Actor*                  mDisplayEntity;
    std::uint64_t           mRenderId;
    float                   mFrameAlpha;
    std::uint32_t           mRenderType;
    bool                    mIgnoreLighting;
};

// The native renderer owns this cache. Only its reference is forwarded; its
// internal layout and lifetime are deliberately not reimplemented here.
struct DisplayedItemRenderState;

using DisplayedItemRenderer = void (*)(
    DisplayedItemRenderInput const&,
    ItemBlockActorHelpers::SpriteCalculatorRefs const&,
    int,
    DisplayedItemRenderState&,
    float,
    bool
);

} // namespace companion::interop
