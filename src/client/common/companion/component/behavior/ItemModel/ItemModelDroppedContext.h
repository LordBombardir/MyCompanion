#pragma once

#include "companion/component/behavior/ItemModel/ItemModelProjection.h"

#include <mutex>
#include <shared_mutex>

namespace companion {

class ItemModelDroppedContext final {
public:
    explicit ItemModelDroppedContext(ItemStack const& item);
    ~ItemModelDroppedContext();

    ItemModelDroppedContext(ItemModelDroppedContext const&)            = delete;
    ItemModelDroppedContext& operator=(ItemModelDroppedContext const&) = delete;

    [[nodiscard]] ItemStack const&                           stack() const;
    [[nodiscard]] static ItemStack const*                    select(ItemStack const* original) noexcept;
    [[nodiscard]] static std::unique_lock<std::shared_mutex> lockRendering();

private:
    std::shared_lock<std::shared_mutex> mLock;
    ItemStack const&                    mOriginal;
    ItemModelProjection                 mProjection;
    ItemModelDroppedContext*            mPrevious;

    static std::shared_mutex                     mMutex;
    static thread_local ItemModelDroppedContext* mCurrent;
};

} // namespace companion
