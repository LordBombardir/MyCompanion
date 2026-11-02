#include "companion/component/behavior/ItemModel/ItemModelGuiBindings.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/types/CustomModelDataComponent.h"
#include "companion/component/types/ItemModelComponent.h"

#include <ll/api/utils/Base64Utils.h>
#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/deps/core/utility/PropertyBag.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/SaveContext.h>

namespace companion {
namespace {

constexpr std::string_view kPrefix    = "companion:item_visual:v1:";
constexpr char             kMarker[]  = "#companion_item_visual";
constexpr char             kCarrier[] = "#banner_patterns";

std::string encode(ItemStackBase const* stack) {
    if (!stack || stack->isNull()
        || (!ComponentStorage::has(*stack, ItemModelComponent::kId)
            && !ComponentStorage::has(*stack, CustomModelDataComponent::kId))) {
        return {};
    }

    auto saved = stack->save(SaveContext{});
    if (!saved) return {};

    auto binary = saved->toBinaryNbt();
    if (binary.size() > 1024 * 1024) return {};

    return std::string(kPrefix) + ll::base64_utils::encode(binary);
}

} // namespace

bool ItemModelGuiBindings::ownsCarrier(std::string const& value) { return value.starts_with(kPrefix); }

bool ItemModelGuiBindings::applyToRenderer(ItemStackBase const* stack, UIPropertyBag& bag) {
    auto const& json = bag.mJsonValue.get();
    if (!json.isObject() || !json.isMember("#item_id_aux")) return false;

    auto value = encode(stack);

    bool const marker  = json.isMember(kMarker);
    bool const carrier = json[kCarrier].isString() && ownsCarrier(json[kCarrier].asString(""));
    if (value.empty()) {
        if (marker) bag.mJsonValue->removeMember(kMarker);
        if (carrier) bag.mJsonValue->removeMember(kCarrier);

        return marker || carrier;
    }

    bool const sameMarker  = json[kMarker].isString() && json[kMarker].asString("") == value;
    bool const sameCarrier = json[kCarrier].isString() && json[kCarrier].asString("") == value;

    if (!sameMarker) (*bag.mJsonValue)[kMarker] = value;
    if (!sameCarrier) (*bag.mJsonValue)[kCarrier] = std::move(value);

    return !sameMarker || !sameCarrier;
}

void ItemModelGuiBindings::setRendererData(ItemRendererData& data, ItemStackBase const& stack) {
    if (auto value = encode(&stack); !value.empty()) data.bannerPatterns = std::move(value);
    else if (ownsCarrier(data.bannerPatterns.get())) data.bannerPatterns = "";
}

std::string ItemModelGuiBindings::read(PropertyBag const* bag) {
    if (!bag || !bag->mJsonValue->isObject()) return {};

    auto const& json = bag->mJsonValue.get();

    // A present marker, including malformed/empty values, prevents borrowing an
    // old carrier left over from a previous item in a reused renderer bag.
    auto const& value = json[json.isMember(kMarker) ? kMarker : kCarrier];
    return value.isString() && ownsCarrier(value.asString("")) ? value.asString("") : std::string{};
}

bool ItemModelGuiBindings::hasPayload(PropertyBag const* bag) {
    if (!bag || !bag->mJsonValue->isObject()) return false;

    auto const& json = bag->mJsonValue.get();
    return json.isMember(kMarker) || (json[kCarrier].isString() && ownsCarrier(json[kCarrier].asString("")));
}

bool ItemModelGuiBindings::usesModel(InventoryItemRenderer const& renderer) {
    auto const& item = renderer.mItemInstance.get();
    return ComponentStorage::has(item, ItemModelComponent::kId)
        || ComponentStorage::has(item, CustomModelDataComponent::kId);
}

} // namespace companion
