#pragma once

#include "companion/runtime/context/MatrixStackScope.h"
#include <mc/deps/minecraft_renderer/game/ItemContextFlags.h>

#include <memory>

class Actor;
class BaseActorRenderContext;
class ItemStack;

namespace companion {

class KineticItemTransformContext final {
public:
    KineticItemTransformContext(
        BaseActorRenderContext& context,
        Actor const&            actor,
        ItemStack const&        item,
        ItemContextFlags        flags,
        bool                    mainHand
    );
    ~KineticItemTransformContext();

    KineticItemTransformContext(KineticItemTransformContext const&)            = delete;
    KineticItemTransformContext& operator=(KineticItemTransformContext const&) = delete;

private:
    std::unique_ptr<MatrixStackScope> mWorld;
    MatrixStack*                      mStack = nullptr;
    KineticItemTransformContext*      mPrevious;

    static thread_local KineticItemTransformContext* mCurrent;
};

} // namespace companion
