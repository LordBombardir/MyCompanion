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

namespace {

constexpr std::string_view kPrefix          = "companion:lodestone:v1:";
constexpr char             kMarker[]        = "#companion_lodestone_tracker";
constexpr char             kCarrier[]       = "#banner_patterns";
constexpr size_t           kMaxBindingBytes = 64 * 1024;

std::string bindingValue(ItemStackBase const* item) {
    if (!item || !ComponentStorage::has(*item, LodestoneTrackerComponent::kId)
        || !LodestoneTrackerBehavior::isCompass(*item))
        return {};

    auto const tracker = LodestoneTrackerComponent::get(*item);
    if (!tracker) return {};

    auto value = Json::FastWriter().write(nbt::toJson(tracker->toNbt()));
    if (value.size() > kMaxBindingBytes) return {};

    return std::string(kPrefix) + value;
}

std::optional<LodestoneTracker> decode(std::string const& value) {
    if (!value.starts_with(kPrefix) || value.size() <= kPrefix.size()
        || value.size() - kPrefix.size() > kMaxBindingBytes)
        return std::nullopt;

    Json::Value json;
    if (!Json::Reader().parse(value.substr(kPrefix.size()), json, false)) return std::nullopt;

    auto raw = nbt::fromJson(json);
    if (!raw) return std::nullopt;

    // JSON lists become canonical NBT int arrays again through the component's
    // normal parser. No other item data is carried by this UI-only envelope.
    auto tracker = LodestoneTracker::parse(*raw);
    return tracker ? std::optional<LodestoneTracker>{std::move(*tracker)} : std::nullopt;
}

} // namespace

bool LodestoneGuiBindings::applyToRenderer(ItemStackBase const* item, UIPropertyBag& bag) {
    auto const& json = bag.mJsonValue.get();
    if (!json.isObject() || !json.isMember("#item_id_aux")) return false;

    auto value = bindingValue(item);

    bool const hadMarker    = json.isMember(kMarker);
    bool const ownedCarrier = json[kCarrier].isString() && json[kCarrier].asString("").starts_with(kPrefix);
    if (value.empty()) {
        if (hadMarker) bag.mJsonValue->removeMember(kMarker);
        if (ownedCarrier) bag.mJsonValue->removeMember(kCarrier);

        return hadMarker || ownedCarrier;
    }

    bool const sameMarker  = json[kMarker].isString() && json[kMarker].asString("") == value;
    bool const sameCarrier = json[kCarrier].isString() && json[kCarrier].asString("") == value;

    if (!sameMarker) (*bag.mJsonValue)[kMarker] = value;

    // Native renderer-data copies retain this string. Compass items do not use
    // banner patterns; other item types and foreign carrier prefixes are kept.
    if (!sameCarrier) (*bag.mJsonValue)[kCarrier] = std::move(value);
    return !sameMarker || !sameCarrier;
}

void LodestoneGuiBindings::setRendererData(ItemRendererData& data, ItemStackBase const& item) {
    auto value = bindingValue(&item);

    if (!value.empty()) data.bannerPatterns = std::move(value);
    else if (data.bannerPatterns->starts_with(kPrefix)) data.bannerPatterns = "";
}

std::optional<LodestoneTracker> LodestoneGuiBindings::read(PropertyBag const* bag) {
    if (!bag) return std::nullopt;

    auto const& json = bag->mJsonValue.get();
    if (!json.isObject()) return std::nullopt;

    // A present marker is authoritative, including an explicit malformed/empty
    // value. Never borrow a stale fallback carrier after the target was cleared.
    auto const& value = json[json.isMember(kMarker) ? kMarker : kCarrier];
    return value.isString() ? decode(value.asString("")) : std::nullopt;
}

bool LodestoneGuiBindings::restore(ItemStackBase& item, std::optional<LodestoneTracker> const& tracker) {
    bool const desired = tracker.has_value() && LodestoneTrackerBehavior::isCompass(item);

    LodestoneTrackerComponent const component;
    if (!desired) {
        if (!ComponentStorage::has(item, LodestoneTrackerComponent::kId)) return false;

        component.remove(item);
        return true;
    }

    auto const current = LodestoneTrackerComponent::get(item);
    if (current && current->mTracked == tracker->mTracked && current->mTarget == tracker->mTarget) return false;

    component.apply(item, tracker->toNbt());
    return true;
}

} // namespace companion
