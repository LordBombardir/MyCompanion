#pragma once

#include "companion/runtime/context/MatrixStackScope.h"
#include <mc/deps/minecraft_renderer/game/ItemContextFlags.h>

#include <memory>

class Actor;
class BaseActorRenderContext;
class ItemStack;

namespace companion {

class InteractItemTransformContext final {
public:
    InteractItemTransformContext(
        BaseActorRenderContext& context,
        Actor const&            actor,
        ItemStack const&        item,
        ItemContextFlags        flags,
        bool                    mainHand
    );
    ~InteractItemTransformContext();

    InteractItemTransformContext(InteractItemTransformContext const&)            = delete;
    InteractItemTransformContext& operator=(InteractItemTransformContext const&) = delete;

private:
    std::unique_ptr<MatrixStackScope> mWorld;
    MatrixStack*                      mStack = nullptr;
    InteractItemTransformContext*     mPrevious;

    static thread_local InteractItemTransformContext* mCurrent;
};

} // namespace companion
