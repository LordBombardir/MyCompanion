#pragma once

#include <mc/world/item/ItemStackBase.h>

namespace companion {

struct ContainerStackLimitContext {
    ItemStackBase const& mStack;
    bool                 mConsumed{false};
};

inline thread_local ContainerStackLimitContext* gContainerStackLimitContext = nullptr;

class ContainerStackLimitGuard final {
public:
    explicit ContainerStackLimitGuard(ItemStackBase const& stack)
    : mContext{stack},
      mPrevious(gContainerStackLimitContext) {
        gContainerStackLimitContext = &mContext;
    }
    ~ContainerStackLimitGuard() { gContainerStackLimitContext = mPrevious; }

    ContainerStackLimitGuard(ContainerStackLimitGuard const&)            = delete;
    ContainerStackLimitGuard& operator=(ContainerStackLimitGuard const&) = delete;

private:
    ContainerStackLimitContext  mContext;
    ContainerStackLimitContext* mPrevious;
};

} // namespace companion
