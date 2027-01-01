#include "companion/component/behavior/TooltipDisplay/TooltipBindings.h"

#include "companion/component/behavior/TooltipDisplay/TooltipSection.h"
#include "companion/component/types/TooltipDisplayComponent.h"

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/screens/controllers/ActiveBundleData.h>
#include <mc/client/gui/screens/controllers/ContainerScreenController.h>
#include <mc/deps/json/Value.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

bool TooltipBindings::apply(
    ContainerScreenController const& controller,
    std::string const&               bindingName,
    std::string const&               bindingNameOverride,
    UIPropertyBag&                   bag
) {
    // Names verified in 26.51 vanilla gameplay UI. Hide only the preview, keeping
    // the bundle's interaction state, selection, contents and cached layout intact.
    if (bindingName != "#show_bundle_tooltip_hover" && bindingName != "#show_bundle_tooltip_pocket"
        && bindingName != "#show_persistent_bundle_hover_text") {
        return false;
    }

    auto const& active             = controller.mBundleHelper->mActiveBundleData.get();
    auto const [collection, index] = active.getCollectionNameAndIndex();
    if (collection.empty() || index < 0) {
        return false;
    }

    auto const& stack = controller._getVisualItemStack(collection, index);

    auto const config = TooltipDisplayComponent::get(stack);
    if (!config
        || !TooltipSectionPolicy(config->hideTooltip, config->hiddenComponents).hides(TooltipSection::BundleContents)
        || !bag.mJsonValue->isObject()) {
        return false;
    }

    auto const& property = bindingNameOverride.empty() ? bindingName : bindingNameOverride;

    (*bag.mJsonValue)[property] = false;
    return true;
}

} // namespace companion
