#pragma once

#include <mc/world/item/ItemStackBase.h>

namespace companion {

inline thread_local ItemStackBase const* gActiveItemStack = nullptr;

struct ActiveItemStackGuard {
    ItemStackBase const* mOld{nullptr};
    explicit ActiveItemStackGuard(ItemStackBase const* stack) : mOld(gActiveItemStack) {
        if (stack != nullptr) {
            gActiveItemStack = stack;
        }
    }

    ~ActiveItemStackGuard() { gActiveItemStack = mOld; }

    ActiveItemStackGuard(ActiveItemStackGuard const&)            = delete;
    ActiveItemStackGuard& operator=(ActiveItemStackGuard const&) = delete;
    ActiveItemStackGuard(ActiveItemStackGuard&&)                 = delete;
    ActiveItemStackGuard& operator=(ActiveItemStackGuard&&)      = delete;
};

} // namespace companion
