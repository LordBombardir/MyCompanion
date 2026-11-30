#include "companion/component/behavior/KineticWeapon/KineticItemTransformContext.h"
#include "companion/interop/ActorFrameAlpha.h"

#include "companion/component/behavior/KineticWeapon/KineticAnimationState.h"

#include <mc/client/gui/screens/ScreenContext.h>
#include <mc/client/renderer/BaseActorRenderContext.h>
#include <mc/deps/renderer/Camera.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

thread_local KineticItemTransformContext* KineticItemTransformContext::mCurrent = nullptr;

KineticItemTransformContext::KineticItemTransformContext(
    BaseActorRenderContext& context,
    Actor const&            actor,
    ItemStack const&        item,
    ItemContextFlags        flags,
    bool                    mainHand
)
: mPrevious(mCurrent) {
    mCurrent = this;
    if (!mainHand || item.isAttachableEquipment()
        || (static_cast<unsigned>(flags) & static_cast<unsigned>(ItemContextFlags::FirstPersonPass)) == 0) {
        return;
    }

    try {
        auto const motion = KineticAnimationState::motion(actor, &item, actorFrameAlpha(context, actor));
        if (!motion) return;

        ScreenContext& screen = context.mScreenContext;
        mce::Camera&   camera = screen.camera;
        MatrixStack&   stack  = camera.worldMatrixStack;
        for (auto* scope = mPrevious; scope; scope = scope->mPrevious) {
            if (scope->mStack == &stack && scope->mWorld) return;
        }

        // Attachables already use the rightitem controller. Generic items need
        // the same dynamic delta applied to their native 45-degree grip.
        mWorld = std::make_unique<MatrixStackScope>(stack);
        mStack = &stack;

        Matrix* matrix = mWorld->matrix();

        constexpr float kModelUnitsPerWorldUnit = 40.0f;

        matrix->translate(
            motion->mFirstPersonOffset.x / kModelUnitsPerWorldUnit,
            motion->mFirstPersonOffset.y / kModelUnitsPerWorldUnit,
            motion->mFirstPersonOffset.z / kModelUnitsPerWorldUnit
        );
        matrix->rotate(45.0f, 0.0f, 1.0f, 0.0f);
        matrix->rotate(motion->mFirstPersonYaw, 0.0f, 1.0f, 0.0f);
        matrix->rotate(motion->mFirstPersonRoll, 0.0f, 0.0f, 1.0f);
        matrix->rotate(-45.0f, 0.0f, 1.0f, 0.0f);
    } catch (...) {
        mWorld.reset();
        mStack = nullptr;
    }
}

KineticItemTransformContext::~KineticItemTransformContext() {
    mWorld.reset();
    mCurrent = mPrevious;
}

} // namespace companion
