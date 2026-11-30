#pragma once

#include "companion/component/types/InstrumentComponent.h"

#include <ll/api/Expected.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/item/ItemStack.h>

class Actor;
class Player;
class Vec3;

namespace companion {

ll::Expected<> registerInstrumentUseHook();
void           unregisterInstrumentUseHook();

class InstrumentUseContext final {
public:
    InstrumentUseContext(Player& player, ItemStack const& source);
    ~InstrumentUseContext();

    InstrumentUseContext(InstrumentUseContext const&)            = delete;
    InstrumentUseContext& operator=(InstrumentUseContext const&) = delete;

    [[nodiscard]] static std::optional<int> durationOverride(ItemStack const& stack);
    [[nodiscard]] static bool
    replaceSound(Actor& actor, SharedTypes::Legacy::LevelSoundEvent event, Vec3 const& position);

private:
    [[nodiscard]] bool isAlive() const;
    [[nodiscard]] bool matches(ItemStackBase const& stack) const;

    Player&                   mPlayer;
    WeakEntityRef             mOwnerRef;
    ItemStack                 mSource;
    std::optional<Instrument> mConfig;
    bool                      mPlayed = false;
    InstrumentUseContext*     mPrevious;

    static thread_local InstrumentUseContext* mCurrent;
};

} // namespace companion
