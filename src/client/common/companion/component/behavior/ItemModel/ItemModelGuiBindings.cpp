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
static constexpr std::string_view ItemModelBindingPrefix    = "companion:item_visual:v1:";
static constexpr char             ItemModelBindingMarker[]  = "#companion_item_visual";
static constexpr char             ItemModelBindingCarrier[] = "#banner_patterns";

static std::string encode(ItemStackBase const* stack) {
    if (!stack || stack->isNull()
        || (!ComponentStorage::has(*stack, ItemModelComponent::Id)
            && !ComponentStorage::has(*stack, CustomModelDataComponent::Id))) {
        return {};
    }

    auto saved = stack->save(SaveContext{});
    if (!saved) return {};

    auto binary = saved->toBinaryNbt();
    if (binary.size() > 1024 * 1024) return {};

    return std::string(ItemModelBindingPrefix) + ll::base64_utils::encode(binary);
}

bool ItemModelGuiBindings::ownsCarrier(std::string const& value) { return value.starts_with(ItemModelBindingPrefix); }

bool ItemModelGuiBindings::applyToRenderer(ItemStackBase const* stack, UIPropertyBag& bag) {
    auto const& json = bag.mJsonValue.get();
    if (!json.isObject() || !json.isMember("#item_id_aux")) return false;

    auto value = encode(stack);

    bool const marker = json.isMember(ItemModelBindingMarker);
    bool const carrier =
        json[ItemModelBindingCarrier].isString() && ownsCarrier(json[ItemModelBindingCarrier].asString(""));
    if (value.empty()) {
        if (marker) bag.mJsonValue->removeMember(ItemModelBindingMarker);
        if (carrier) bag.mJsonValue->removeMember(ItemModelBindingCarrier);

        return marker || carrier;
    }

    bool const sameMarker =
        json[ItemModelBindingMarker].isString() && json[ItemModelBindingMarker].asString("") == value;
    bool const sameCarrier =
        json[ItemModelBindingCarrier].isString() && json[ItemModelBindingCarrier].asString("") == value;

    if (!sameMarker) (*bag.mJsonValue)[ItemModelBindingMarker] = value;
    if (!sameCarrier) (*bag.mJsonValue)[ItemModelBindingCarrier] = std::move(value);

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
    auto const& value = json[json.isMember(ItemModelBindingMarker) ? ItemModelBindingMarker : ItemModelBindingCarrier];
    return value.isString() && ownsCarrier(value.asString("")) ? value.asString("") : std::string{};
}

bool ItemModelGuiBindings::hasPayload(PropertyBag const* bag) {
    if (!bag || !bag->mJsonValue->isObject()) return false;

    auto const& json = bag->mJsonValue.get();
    return json.isMember(ItemModelBindingMarker)
        || (json[ItemModelBindingCarrier].isString() && ownsCarrier(json[ItemModelBindingCarrier].asString("")));
}

bool ItemModelGuiBindings::usesModel(InventoryItemRenderer const& renderer) {
    auto const& item = renderer.mItemInstance.get();
    return ComponentStorage::has(item, ItemModelComponent::Id)
        || ComponentStorage::has(item, CustomModelDataComponent::Id);
}

} // namespace companion
