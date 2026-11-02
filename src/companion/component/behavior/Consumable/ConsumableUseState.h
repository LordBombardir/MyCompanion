#pragma once

#include <mc/deps/shared_types/legacy/item/UseAnimation.h>

#include <cstdint>
#include <optional>

class ItemStackBase;
class Player;

namespace companion {

// A server-captured consumption pose, independent of Molang or render objects.
// Instant consumption has no ongoing pose. Gameplay effects are not part of it.
struct ConsumableUseState {
    SharedTypes::Legacy::UseAnimation mAnimation;
    int                               mDuration;
    int                               mRemaining;

    [[nodiscard]] bool                              isValid() const noexcept;
    [[nodiscard]] static bool                       isAnimation(unsigned animation) noexcept;
    [[nodiscard]] std::optional<ConsumableUseState> advanced(std::uint64_t ticks) const noexcept;

    [[nodiscard]] float startupProgress() const;
    [[nodiscard]] float intervalProgress() const;
    [[nodiscard]] float normalizedProgress() const;
    [[nodiscard]] float chargeProgress() const;

    [[nodiscard]] static std::optional<ConsumableUseState>
    capture(Player const& player, ItemStackBase const* rendered = nullptr);
};

} // namespace companion
