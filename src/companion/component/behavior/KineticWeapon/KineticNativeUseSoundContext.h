#pragma once

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/item/HandSlot.h>

#include <optional>

class ItemStackBase;
class Player;
struct SoundEventIdentifier;

namespace companion {

// Masks the exact use_modifiers.start_sound source for one native item use.
// The custom kinetic initializer supplies its optional server-owned sound.
class KineticNativeUseSoundContext final {
public:
    KineticNativeUseSoundContext(Player& player, ItemStackBase const& item, HandSlot hand) noexcept;
    ~KineticNativeUseSoundContext();

    KineticNativeUseSoundContext(KineticNativeUseSoundContext const&)            = delete;
    KineticNativeUseSoundContext& operator=(KineticNativeUseSoundContext const&) = delete;

    [[nodiscard]] static bool suppresses(Player const& player, ::SoundEventIdentifier const& sound) noexcept;

private:
    Player*                       mPlayer;
    std::optional<WeakEntityRef>  mOwner;
    ::SoundEventIdentifier const* mNativeSound = nullptr;
    KineticNativeUseSoundContext* mPrevious;

    static thread_local KineticNativeUseSoundContext* mCurrent;
};

} // namespace companion
