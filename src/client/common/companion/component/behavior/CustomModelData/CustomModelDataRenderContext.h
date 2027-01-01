#pragma once

#include "companion/component/structs/CustomModelData.h"

#include <memory>

class Actor;
class ItemStackBase;
class RenderParams;

namespace companion {

// Attachable RenderParams are copied from the actor and can lack an item.
// Keep the exact native render argument only for the synchronous call.
class CustomModelDataRenderContext final {
public:
    CustomModelDataRenderContext(Actor const& actor, ItemStackBase const& item);
    ~CustomModelDataRenderContext();

    CustomModelDataRenderContext(CustomModelDataRenderContext const&)            = delete;
    CustomModelDataRenderContext& operator=(CustomModelDataRenderContext const&) = delete;

    [[nodiscard]] static ItemStackBase const*                   item(RenderParams const& params);
    [[nodiscard]] static std::shared_ptr<CustomModelData const> snapshot(RenderParams const& params);

private:
    Actor const&                                      mActor;
    ItemStackBase const&                              mItem;
    CustomModelDataRenderContext*                     mPrevious;
    std::shared_ptr<CustomModelData const>            mData;
    bool                                              mCaptured = false;
    static thread_local CustomModelDataRenderContext* mCurrent;
};

} // namespace companion
