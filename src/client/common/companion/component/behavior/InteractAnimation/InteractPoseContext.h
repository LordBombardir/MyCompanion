#pragma once

#include <mc/util/MolangScriptArg.h>
#include <mc/world/item/HandSlot.h>

#include <array>
#include <cstddef>
#include <optional>

class Actor;
class MolangVariable;
class MolangVariableMap;
class RenderParams;

namespace companion {

// Supplies spear attack or resting first-person inputs for one pose calculation.
// A resource pack without these inputs keeps its own animation unchanged.
class InteractPoseContext final {
public:
    enum class Mode { Attack, FirstPersonRest };

    explicit InteractPoseContext(RenderParams& params, HandSlot hand = HandSlot::Mainhand, Mode mode = Mode::Attack);
    ~InteractPoseContext();

    InteractPoseContext(InteractPoseContext const&)            = delete;
    InteractPoseContext& operator=(InteractPoseContext const&) = delete;

    [[nodiscard]] static RenderParams& rootParams(RenderParams& params);
    [[nodiscard]] static bool          hasStabInputs(RenderParams& params, HandSlot hand);
    [[nodiscard]] static bool          hasFirstPersonRestInputs(RenderParams& params);

private:
    struct SavedVariable {
        MolangVariable*                mVariable = nullptr;
        std::optional<MolangScriptArg> mValue;
        MolangScriptArg*               mPublicTarget = nullptr;
        std::optional<MolangScriptArg> mPublicValue;
    };

    void restore();

    Actor*                        mActor;
    MolangVariableMap*            mVariables;
    HandSlot                      mHand;
    Mode                          mMode;
    std::array<SavedVariable, 11> mSaved;
    std::size_t                   mCount = 0;
    InteractPoseContext*          mPrevious;

    static thread_local InteractPoseContext* mCurrent;
};

} // namespace companion
