#pragma once

#include <mc/world/item/HandSlot.h>

#include <optional>

class Player;

namespace companion {

class KineticWeaponUseContext final {
public:
    explicit KineticWeaponUseContext(Player const& player, HandSlot hand = HandSlot::Mainhand);
    ~KineticWeaponUseContext();

    KineticWeaponUseContext(KineticWeaponUseContext const&)            = delete;
    KineticWeaponUseContext& operator=(KineticWeaponUseContext const&) = delete;

    [[nodiscard]] bool wasUsed() const { return mUsed; }
    static void        markUsed(Player const& player);

    [[nodiscard]] static std::optional<HandSlot> hand(Player const* player = nullptr);

private:
    Player const*            mPlayer;
    bool                     mUsed = false;
    HandSlot                 mHand;
    KineticWeaponUseContext* mPrevious;

    static thread_local KineticWeaponUseContext* mCurrent;
};

} // namespace companion
