#pragma once

#include "companion/component/behavior/InteractAnimation/InteractHandMotion.h"

#include <mc/deps/minecraft_renderer/game/ItemContextFlags.h>
#include <mc/world/item/HandSlot.h>

#include <mutex>
#include <shared_mutex>

class ItemStack;
class Player;
class Actor;

namespace companion {

class InteractRenderContext final {
public:
    InteractRenderContext(Player* player, ItemStack const& item, HandSlot hand = HandSlot::Mainhand);
    ~InteractRenderContext();

    InteractRenderContext(InteractRenderContext const&)            = delete;
    InteractRenderContext& operator=(InteractRenderContext const&) = delete;

    [[nodiscard]] static bool suppressLegacySwing() noexcept;
    [[nodiscard]] static std::optional<InteractHandMotion>
    motion(Actor const& actor, ItemStack const& item, bool mainHand, ItemContextFlags flags, float frameAlpha);
    static void                                              setEnabled(bool enabled) noexcept;
    [[nodiscard]] static std::unique_lock<std::shared_mutex> lockRendering();

private:
    std::shared_lock<std::shared_mutex> mLock;
    bool                                mSuppressLegacy = false;
    Player*                             mPlayer         = nullptr;
    ItemStack const*                    mItem           = nullptr;
    int                                 mDuration       = 0;
    HandSlot                            mHand           = HandSlot::Mainhand;
    InteractAnimationType               mType           = InteractAnimationType::None;
    InteractRenderContext*              mPrevious;

    static std::shared_mutex                   mMutex;
    static thread_local InteractRenderContext* mCurrent;
};

} // namespace companion
