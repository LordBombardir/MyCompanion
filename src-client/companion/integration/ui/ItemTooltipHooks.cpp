#include "companion/component/behavior/TooltipDisplay/TooltipDisplayBehavior.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/screens/models/ClientInstanceModel.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ClientInstanceModelGetFormattedHoverTextHook,
    ll::memory::HookPriority::Normal,
    ClientInstanceModel,
    &ClientInstanceModel::$getFormattedHoverText,
    std::string,
    ItemStackBase const& item,
    bool const           showCategory
) {
    if (TooltipDisplayBehavior::hidesTooltip(item)) {
        return "";
    }

    return TooltipDisplayBehavior::filterText(origin(item, showCategory), item);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetFormattedHovertextHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getFormattedHovertext,
    Bedrock::Safety::RedactableString,
    Level& level,
    bool   showCategory
) {
    if (TooltipDisplayBehavior::hidesTooltip(*this)) {
        return Bedrock::Safety::RedactableString("");
    }

    ActiveItemStackGuard const guard(this);

    return origin(level, showCategory);
}

} // namespace companion
