#pragma once

namespace companion {

// A player-authored BlockActorData packet must never replace the server key
// predicate through a nested native load of otherwise editable block data.
class LockBlockLoadContext final {
public:
    explicit LockBlockLoadContext(bool playerUpdate) : mPrevious(sUntrusted) {
        sUntrusted = sUntrusted || playerUpdate;
    }

    ~LockBlockLoadContext() { sUntrusted = mPrevious; }

    LockBlockLoadContext(LockBlockLoadContext const&)            = delete;
    LockBlockLoadContext& operator=(LockBlockLoadContext const&) = delete;

    [[nodiscard]] static bool trusted() { return !sUntrusted; }

private:
    bool                            mPrevious;
    inline static thread_local bool sUntrusted = false;
};

} // namespace companion
