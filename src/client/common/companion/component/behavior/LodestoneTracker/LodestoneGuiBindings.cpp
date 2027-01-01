#include "companion/component/behavior/LodestoneTracker/LodestoneGuiBindings.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/types/LodestoneTrackerComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/deps/core/utility/PropertyBag.h>
#include <mc/deps/json/FastWriter.h>
#include <mc/deps/json/Reader.h>
#include <mc/world/item/ItemStackBase.h>

#include <string>
#include <string_view>

namespace companion {

static constexpr std::string_view LodestoneBindingPrefix    = "companion:lodestone:v1:";
static constexpr char             LodestoneBindingMarker[]  = "#companion_lodestone_tracker";
static constexpr char             LodestoneBindingCarrier[] = "#banner_patterns";
static constexpr size_t           MaxLodestoneBindingBytes  = 64 * 1024;

static std::string bindingValue(ItemStackBase const* item) {
    if (!item || !ComponentStorage::has(*item, LodestoneTrackerComponent::Id)
        || !LodestoneTrackerBehavior::isCompass(*item))
        return {};

    auto const tracker = LodestoneTrackerComponent::get(*item);
    if (!tracker) return {};

    auto value = Json::FastWriter().write(nbt::toJson(tracker->toNbt()));
    if (value.size() > MaxLodestoneBindingBytes) return {};

    return std::string(LodestoneBindingPrefix) + value;
}

static std::optional<LodestoneTracker> decode(std::string const& value) {
    if (!value.starts_with(LodestoneBindingPrefix) || value.size() <= LodestoneBindingPrefix.size()
        || value.size() - LodestoneBindingPrefix.size() > MaxLodestoneBindingBytes)
        return std::nullopt;

    Json::Value json;
    if (!Json::Reader().parse(value.substr(LodestoneBindingPrefix.size()), json, false)) return std::nullopt;

    auto raw = nbt::fromJson(json);
    if (!raw) return std::nullopt;

    // JSON lists become canonical NBT int arrays again through the component's
    // normal parser. No other item data is carried by this UI-only envelope.
    auto tracker = LodestoneTracker::parse(*raw);
    return tracker ? std::optional<LodestoneTracker>{std::move(*tracker)} : std::nullopt;
}

bool LodestoneGuiBindings::applyToRenderer(ItemStackBase const* item, UIPropertyBag& bag) {
    auto const& json = bag.mJsonValue.get();
    if (!json.isObject() || !json.isMember("#item_id_aux")) return false;

    auto value = bindingValue(item);

    bool const hadMarker    = json.isMember(LodestoneBindingMarker);
    bool const ownedCarrier = json[LodestoneBindingCarrier].isString()
                           && json[LodestoneBindingCarrier].asString("").starts_with(LodestoneBindingPrefix);
    if (value.empty()) {
        if (hadMarker) bag.mJsonValue->removeMember(LodestoneBindingMarker);
        if (ownedCarrier) bag.mJsonValue->removeMember(LodestoneBindingCarrier);

        return hadMarker || ownedCarrier;
    }

    bool const sameMarker =
        json[LodestoneBindingMarker].isString() && json[LodestoneBindingMarker].asString("") == value;
    bool const sameCarrier =
        json[LodestoneBindingCarrier].isString() && json[LodestoneBindingCarrier].asString("") == value;

    if (!sameMarker) (*bag.mJsonValue)[LodestoneBindingMarker] = value;

    // Native renderer-data copies retain this string. Compass items do not use
    // banner patterns; other item types and foreign carrier prefixes are kept.
    if (!sameCarrier) (*bag.mJsonValue)[LodestoneBindingCarrier] = std::move(value);
    return !sameMarker || !sameCarrier;
}

void LodestoneGuiBindings::setRendererData(ItemRendererData& data, ItemStackBase const& item) {
    auto value = bindingValue(&item);

    if (!value.empty()) data.bannerPatterns = std::move(value);
    else if (data.bannerPatterns->starts_with(LodestoneBindingPrefix)) data.bannerPatterns = "";
}

std::optional<LodestoneTracker> LodestoneGuiBindings::read(PropertyBag const* bag) {
    if (!bag) return std::nullopt;

    auto const& json = bag->mJsonValue.get();
    if (!json.isObject()) return std::nullopt;

    // A present marker is authoritative, including an explicit malformed/empty
    // value. Never borrow a stale fallback carrier after the target was cleared.
    auto const& value = json[json.isMember(LodestoneBindingMarker) ? LodestoneBindingMarker : LodestoneBindingCarrier];
    return value.isString() ? decode(value.asString("")) : std::nullopt;
}

bool LodestoneGuiBindings::restore(ItemStackBase& item, std::optional<LodestoneTracker> const& tracker) {
    bool const desired = tracker.has_value() && LodestoneTrackerBehavior::isCompass(item);

    LodestoneTrackerComponent const component;
    if (!desired) {
        if (!ComponentStorage::has(item, LodestoneTrackerComponent::Id)) return false;

        component.remove(item);
        return true;
    }

    auto const current = LodestoneTrackerComponent::get(item);
    if (current && current->mTracked == tracker->mTracked && current->mTarget == tracker->mTarget) return false;

    component.apply(item, tracker->toNbt());
    return true;
}

} // namespace companion
