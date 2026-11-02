#pragma once

#include <mc/util/MolangScriptArg.h>

#include <array>
#include <cstddef>
#include <optional>

class Actor;
class MolangVariable;
class MolangVariableMap;
class RenderParams;

namespace companion {

// Projects only an active charge into the native player controllers. Neither
// the shared Item nor the actor's persistent Molang variables are modified.
class KineticPoseContext final {
public:
    explicit KineticPoseContext(RenderParams& params);
    ~KineticPoseContext();

    KineticPoseContext(KineticPoseContext const&)            = delete;
    KineticPoseContext& operator=(KineticPoseContext const&) = delete;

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
    std::array<SavedVariable, 13> mSaved;
    std::size_t                   mCount = 0;
    KineticPoseContext*           mPrevious;

    static thread_local KineticPoseContext* mCurrent;
};

} // namespace companion
