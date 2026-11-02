#pragma once

#include <mc/deps/shared_types/legacy/item/UseAnimation.h>

#include <mutex>
#include <optional>
#include <shared_mutex>

class Item;
class ItemStack;
class Player;

namespace companion {

class ConsumableRenderContext final {
public:
    ConsumableRenderContext(Player* player, ItemStack const& item);
    ~ConsumableRenderContext();

    ConsumableRenderContext(ConsumableRenderContext const&)            = delete;
    ConsumableRenderContext& operator=(ConsumableRenderContext const&) = delete;

    [[nodiscard]] static unsigned animation(Item const* item) noexcept;
    // Patches change only between complete first-person render calls.
    [[nodiscard]] static std::unique_lock<std::shared_mutex> lockRendering();

private:
    std::shared_lock<std::shared_mutex>              mLock;
    Item const*                                      mNativeItem = nullptr;
    std::optional<SharedTypes::Legacy::UseAnimation> mAnimation;
    ConsumableRenderContext*                         mPrevious;

    static std::shared_mutex                     mMutex;
    static thread_local ConsumableRenderContext* mCurrent;
};

} // namespace companion
