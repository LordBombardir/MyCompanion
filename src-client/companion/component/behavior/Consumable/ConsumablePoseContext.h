#pragma once

#include <ll/api/Expected.h>
#include <mc/util/MolangScriptArg.h>
#include <mc/util/MolangVariableIndex.h>
#include <mc/world/item/HandSlot.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

class Actor;
class MolangVariable;
class MolangVariableMap;
class RenderParams;
class ItemStackBase;

namespace companion {

ll::Expected<> registerConsumablePlayerAnimationHooks();
void           unregisterConsumablePlayerAnimationHooks();

// Supplies native controller inputs only while calculating this actor's pose.
// Values, their original types and nested scopes are restored on exit.
class ConsumablePoseContext final {
public:
    explicit ConsumablePoseContext(RenderParams& params);
    ~ConsumablePoseContext();

    ConsumablePoseContext(ConsumablePoseContext const&)            = delete;
    ConsumablePoseContext& operator=(ConsumablePoseContext const&) = delete;

    [[nodiscard]] static std::optional<bool> blockingOverride(Actor const& actor) noexcept;
    [[nodiscard]] static std::optional<int>  remainingOverride(Actor const& actor) noexcept;
    [[nodiscard]] static std::optional<std::string_view>
    equipmentNameOverride(Actor const& actor, HandSlot hand, ItemStackBase const* rendered = nullptr);

private:
    struct SavedVariable {
        MolangVariable*                mVariable = nullptr;
        std::optional<MolangScriptArg> mValue;
        MolangScriptArg*               mPublicTarget = nullptr;
        std::optional<MolangScriptArg> mPublicValue;
    };

    void set(MolangVariableIndex index, float value);
    void restore();

    Actor*                          mActor;
    MolangVariableMap*              mVariables;
    std::array<SavedVariable, 10>   mSaved;
    std::size_t                     mCount = 0;
    std::optional<bool>             mBlocking;
    std::optional<int>              mRemaining;
    std::optional<std::string_view> mEquipmentName;
    ConsumablePoseContext*          mPrevious;

    static thread_local ConsumablePoseContext* mCurrent;
};

} // namespace companion
