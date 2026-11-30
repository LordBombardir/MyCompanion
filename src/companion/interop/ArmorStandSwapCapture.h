#pragma once

#include <mc/deps/shared_types/legacy/EquipmentSlot.h>
#include <mc/world/item/HandSlot.h>

#include <cstddef>

class ArmorStand;
class Player;

namespace companion {

// Capture in the native ArmorStand::getInteraction swap callback. The first
// word belongs to the function wrapper, followed by the four captured values.
struct ArmorStandSwapCapture {
    void const*                        mOperations;
    Player*                            mPlayer;
    ArmorStand*                        mStand;
    SharedTypes::Legacy::EquipmentSlot mSlot;
    HandSlot                           mHand;
};
static_assert(offsetof(ArmorStandSwapCapture, mHand) == 0x1C);

} // namespace companion
