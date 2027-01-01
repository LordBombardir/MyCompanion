#include "companion/component/behavior/InteractAnimation/InteractItemTransformContext.h"

#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"

#include <mc/client/gui/screens/ScreenContext.h>
#include <mc/client/renderer/BaseActorRenderContext.h>
#include <mc/deps/renderer/Camera.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

thread_local InteractItemTransformContext* InteractItemTransformContext::mCurrent = nullptr;

InteractItemTransformContext::InteractItemTransformContext(
    BaseActorRenderContext& context,
    Actor const&            actor,
    ItemStack const&        item,
    ItemContextFlags        flags,
    bool                    mainHand
)
: mPrevious(mCurrent) {
    mCurrent = this;
    try {
        auto const motion = InteractRenderContext::motion(actor, item, mainHand, flags, context.mFrameAlpha);
        if (!motion || (mainHand && item.isAttachableEquipment())) return;

        // Main-hand attachables receive the native rightitem spear pose.
        // The separate offhand renderer has no matching spear controller.
        ScreenContext& screen = context.mScreenContext;
        mce::Camera&   camera = screen.camera;
        MatrixStack&   stack  = camera.worldMatrixStack;
        for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
            if (scope->mStack == &stack && scope->mWorld) return;
        }

        mWorld = std::make_unique<MatrixStackScope>(stack);
        mStack = &stack;

        Matrix*     matrix     = mWorld->matrix();
        float const handedness = mainHand ? 1.0f : -1.0f;

        matrix->translate(handedness * motion->mOffset.x, motion->mOffset.y, motion->mOffset.z);
        if (motion->mGripYaw != 0.0f) matrix->rotate(handedness * motion->mGripYaw, 0.0f, 1.0f, 0.0f);
        matrix->rotate(handedness * motion->mRotation.y, 0.0f, 1.0f, 0.0f);
        matrix->rotate(handedness * motion->mRotation.z, 0.0f, 0.0f, 1.0f);
        if (motion->mRotation.x != 0.0f) matrix->rotate(motion->mRotation.x, 1.0f, 0.0f, 0.0f);
        if (motion->mGripYaw != 0.0f) matrix->rotate(-handedness * motion->mGripYaw, 0.0f, 1.0f, 0.0f);
    } catch (...) {
        mWorld.reset();
        mStack = nullptr;
    }
}

InteractItemTransformContext::~InteractItemTransformContext() {
    mWorld.reset();
    mCurrent = mPrevious;
}

} // namespace companion
