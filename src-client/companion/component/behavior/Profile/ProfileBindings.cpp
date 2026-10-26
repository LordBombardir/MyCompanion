#include "companion/component/behavior/Profile/ProfileBindings.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/types/ProfileComponent.h"

#include <ll/api/utils/Base64Utils.h>
#include <mc/client/gui/controls/UIPropertyBag.h>
#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>
#include <mc/client/gui/screens/ItemRendererData.h>
#include <mc/deps/core/utility/PropertyBag.h>
#include <mc/deps/json/Value.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

namespace {

constexpr std::string_view kPrefix = "companion:profile:";

// 26.51.1: renderGuiItemInChunk's entity/block-actor path, also selected
// by renderGuiItemNew for skulls. The SDK omits the enum's enumerators.
constexpr auto kBlockActorRenderType = static_cast<ItemRenderChunkType>(12);

std::string bindingValue(ItemStackBase const* stack) {
    if (!stack || !ProfileBehavior::isPlayerHead(*stack)) {
        return {};
    }

    auto profile = ProfileComponent::get(*stack);
    if (!profile) {
        return {};
    }

    return std::string(kPrefix) + ll::base64_utils::encode(ProfileComponent::encode(*profile).toBinaryNbt());
}

} // namespace

bool ProfileBindings::apply(ItemStackBase const* stack, UIPropertyBag& bag) {
    if (!bag.mJsonValue->isObject()) {
        return false;
    }

    auto value = bindingValue(stack);

    auto const& json       = bag.mJsonValue.get();
    bool const  hadMarker  = json.isMember("#companion_profile");
    bool const  hadCarrier = json.isMember("#banner_patterns") && json["#banner_patterns"].isString()
                          && json["#banner_patterns"].asString("").starts_with(kPrefix);

    bool changed = false;
    if (!value.empty()) {
        // clang-format off
        changed = !hadMarker || !json["#companion_profile"].isString()
                             || json["#companion_profile"].asString("") != value
                             || !hadCarrier
                             || json["#banner_patterns"].asString("") != value;
        // clang-format on

        (*bag.mJsonValue)["#companion_profile"] = value;
        // This existing native string binding survives UI renderer-data copies.
        // Player heads do not use banner patterns.
        (*bag.mJsonValue)["#banner_patterns"] = std::move(value);
    } else {
        changed = hadMarker || hadCarrier;
        bag.mJsonValue->removeMember("#companion_profile");

        if (hadCarrier) {
            bag.mJsonValue->removeMember("#banner_patterns");
        }
    }

    return changed;
}

bool ProfileBindings::applyToRenderer(ItemStackBase const* stack, UIPropertyBag& bag) {
    // Bindings can arrive by hash, and cursor banner bindings run after the
    // item-id binding. Reapply on the actual renderer bag after each binding;
    // labels and other controls do not have #item_id_aux.
    return bag.mJsonValue->isObject() && bag.mJsonValue->isMember("#item_id_aux") && apply(stack, bag);
}

void ProfileBindings::setRendererData(ItemRendererData& data, ItemStackBase const& stack) {
    if (auto value = bindingValue(&stack); !value.empty()) {
        data.bannerPatterns = std::move(value);
    } else if (data.bannerPatterns->starts_with(kPrefix)) {
        data.bannerPatterns = "";
    }
}

bool ProfileBindings::updateRenderer(InventoryItemRenderer& renderer, PropertyBag const* bag) {
    auto& stack = renderer.mItemInstance.get();

    bool const hadProfile = ComponentStorage::has(stack, ProfileComponent::kId);
    ComponentStorage::remove(stack, ProfileComponent::kId);
    if (hadProfile) {
        renderer.mItemRenderType = InventoryItemRenderer::getRenderTypeFromItem(stack);
    }

    if (!bag || !ProfileBehavior::isPlayerHead(stack)) {
        return hadProfile;
    }

    auto const& json = bag->mJsonValue.get();
    if (!json.isObject()) {
        return hadProfile;
    }

    std::string value;
    for (auto const* key : {"#companion_profile", "#banner_patterns"}) {
        if (json[key].isString()) {
            auto candidate = json[key].asString("");
            if (candidate.starts_with(kPrefix)) {
                value = std::move(candidate);
                break;
            }
        }
    }

    if (value.empty()) {
        return hadProfile;
    }

    auto encoded = std::string_view(value).substr(kPrefix.size());
    if (encoded.empty() || encoded.size() > 2 * 1024 * 1024 || encoded.size() % 4 != 0) {
        return hadProfile;
    }

    bool padding = false;

    size_t paddingCount = 0;
    for (unsigned char c : encoded) {
        if (c == '=') {
            padding = true;
            if (++paddingCount > 2) {
                return hadProfile;
            }
        } else if (
            padding
            || !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/')
        ) {
            return hadProfile;
        }
    }

    auto tag = CompoundTag::fromBinaryNbt(ll::base64_utils::decode(encoded));
    if (!tag) {
        return hadProfile;
    }

    auto normalized = ProfileComponent().normalize(CompoundTagVariant(std::move(*tag)));
    if (normalized) {
        ComponentStorage::set(stack, ProfileComponent::kId, std::move(*normalized));
        renderer.mItemRenderType = kBlockActorRenderType;
        // Profile images arrive asynchronously and are not part of vanilla's
        // id/aux GUI cache key. Keep custom heads live rather than baking Steve.
        renderer.mCachedProperties->mCacheVersion = -1;
        return true;
    }

    return hadProfile;
}

bool ProfileBindings::usesModel(InventoryItemRenderer const& renderer) {
    auto const& stack = renderer.mItemInstance.get();
    return ProfileBehavior::isPlayerHead(stack) && ComponentStorage::has(stack, ProfileComponent::kId);
}

} // namespace companion
