#include "companion/component/behavior/Instrument/InstrumentTooltipBehavior.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipBehavior.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayBehavior.h"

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

    return origin(item, showCategory);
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
    return TooltipDisplayBehavior::buildText(*this, level, showCategory, [&] {
        auto text = origin(level, showCategory);

        InstrumentTooltipBehavior::append(*this, text);
        JukeboxTooltipBehavior::append(*this, text);
        return text;
    });
}

} // namespace companion
