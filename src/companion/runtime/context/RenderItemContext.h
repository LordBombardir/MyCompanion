#pragma once

class ItemStackBase;

namespace companion {

// A visual replacement must not change the item used by gameplay pose checks.
// The references are scoped to a synchronous render call, never cached by actor.
class RenderItemContext final {
public:
    RenderItemContext(ItemStackBase const& original, ItemStackBase const& rendered)
    : mOriginal(&original),
      mRendered(&rendered),
      mPrevious(sCurrent) {
        sCurrent = this;
    }

    ~RenderItemContext() { sCurrent = mPrevious; }

    RenderItemContext(RenderItemContext const&)            = delete;
    RenderItemContext& operator=(RenderItemContext const&) = delete;

    [[nodiscard]] static ItemStackBase const* original(ItemStackBase const* item) {
        for (auto* scope = sCurrent; scope; scope = scope->mPrevious) {
            if (item == scope->mRendered) item = scope->mOriginal;
        }
        return item;
    }

private:
    ItemStackBase const*                          mOriginal;
    ItemStackBase const*                          mRendered;
    RenderItemContext*                            mPrevious;
    inline static thread_local RenderItemContext* sCurrent = nullptr;
};

} // namespace companion
