#include "companion/component/behavior/CustomModelData/CustomModelDataRenderContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/model/models/DataDrivenModel.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    AttachableSetupComponentsHook,
    ll::memory::HookPriority::Normal,
    DataDrivenModel,
    &DataDrivenModel::setupAttachableNoChecks,
    void,
    ItemStack const&           item,
    AttachableSlotIndex const& slot,
    RenderParams&              params,
    Actor&                     actor,
    bool                       firstPerson,
    bool                       offhand
) {
    CustomModelDataRenderContext const modelData(actor, item);
    origin(item, slot, params, actor, firstPerson, offhand);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    AttachableRenderComponentsHook,
    ll::memory::HookPriority::Normal,
    DataDrivenModel,
    &DataDrivenModel::renderAttachableNoChecks,
    void,
    ItemStack const&           item,
    AttachableSlotIndex const& slot,
    RenderParams&              params,
    Actor&                     actor
) {
    CustomModelDataRenderContext const modelData(actor, item);
    origin(item, slot, params, actor);
}

} // namespace companion
