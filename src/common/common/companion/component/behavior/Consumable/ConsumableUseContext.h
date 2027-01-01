#pragma once

class Player;

namespace companion {

// Records successful use inside an already permitted GameMode operation. A cancelled
// native event never reaches the item hook and cannot be turned into a custom use.
class ConsumableUseContext final {
public:
    explicit ConsumableUseContext(Player const& player);
    ~ConsumableUseContext();

    ConsumableUseContext(ConsumableUseContext const&)            = delete;
    ConsumableUseContext& operator=(ConsumableUseContext const&) = delete;

    [[nodiscard]] bool wasUsed() const { return mUsed; }
    static void        markUsed(Player const& player);

private:
    Player const*         mPlayer;
    bool                  mUsed = false;
    ConsumableUseContext* mPrevious;

    static thread_local ConsumableUseContext* mCurrent;
};

} // namespace companion
