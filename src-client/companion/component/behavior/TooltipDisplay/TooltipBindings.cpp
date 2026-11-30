#include "companion/component/behavior/TooltipDisplay/TooltipBindings.h"

#include "companion/component/behavior/TooltipDisplay/TooltipSection.h"
#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/interop/NativeMember.h"

#include <ll/api/memory/Signature.h>
#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/screens/controllers/ContainerScreenController.h>
#include <mc/deps/json/Value.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

namespace {

using GetBundleLocation = std::pair<std::string, int> (ActiveBundleData::*)() const;

GetBundleLocation getBundleLocation() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for ActiveBundleData::getCollectionNameAndIndex.
    static auto const get = nativeMember<GetBundleLocation>(
        "55 41 57 41 56 41 55 41 54 56 57 53 48 83 EC 28 48 8D 6C 24 20 48 C7 45 00 FE FF FF FF 48 89 D6 48 89 CF"_sig
            .resolve()
    );
    return get;
}

} // namespace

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

    auto const location = getBundleLocation();
    if (!location) return false;

    auto const& active             = controller.mBundleHelper->mActiveBundleData.get();
    auto const [collection, index] = (active.*location)();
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
