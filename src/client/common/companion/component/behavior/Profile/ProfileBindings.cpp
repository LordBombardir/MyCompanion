#include "companion/component/behavior/Profile/ProfileBindings.h"
#include "companion/component/util/Base64Utils.h"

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

static constexpr std::string_view ProfileBindingPrefix = "companion:profile:";

// 26.51.1: renderGuiItemInChunk's entity/block-actor path, also selected
// by renderGuiItemNew for skulls. The SDK omits the enum's enumerators.
static constexpr auto ProfileBlockActorRenderType = static_cast<ItemRenderChunkType>(12);

static std::string bindingValue(ItemStackBase const* stack) {
    if (!stack || !ComponentStorage::has(*stack, ProfileComponent::Id) || !ProfileBehavior::isPlayerHead(*stack)) {
        return {};
    }

    auto profile = ProfileComponent::get(*stack);
    if (!profile) {
        return {};
    }

    return std::string(ProfileBindingPrefix)
         + ll::base64_utils::encode(ProfileComponent::encode(*profile).toBinaryNbt());
}

bool ProfileBindings::apply(ItemStackBase const* stack, UIPropertyBag& bag) {
    if (!bag.mJsonValue->isObject()) {
        return false;
    }

    auto value = bindingValue(stack);

    auto const& json       = bag.mJsonValue.get();
    bool const  hadMarker  = json.isMember("#companion_profile");
    bool const  hadCarrier = json.isMember("#banner_patterns") && json["#banner_patterns"].isString()
                          && json["#banner_patterns"].asString("").starts_with(ProfileBindingPrefix);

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
    } else if (data.bannerPatterns->starts_with(ProfileBindingPrefix)) {
        data.bannerPatterns = "";
    }
}

bool ProfileBindings::updateRenderer(InventoryItemRenderer& renderer, PropertyBag const* bag) {
    auto& stack = renderer.mItemInstance.get();

    bool const hadProfile = ComponentStorage::has(stack, ProfileComponent::Id);
    ComponentStorage::remove(stack, ProfileComponent::Id);
    if (hadProfile) {
        renderer.mItemRenderType = InventoryItemRenderer::getRenderTypeFromItem(stack);
    }

    if (!bag) {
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
            if (candidate.starts_with(ProfileBindingPrefix)) {
                value = std::move(candidate);
                break;
            }
        }
    }

    if (value.empty() || !ProfileBehavior::isPlayerHead(stack)) {
        return hadProfile;
    }

    auto encoded = std::string_view(value).substr(ProfileBindingPrefix.size());
    if (encoded.size() > 2 * 1024 * 1024 || !Base64Utils::isValid(encoded)) return hadProfile;

    auto tag = CompoundTag::fromBinaryNbt(ll::base64_utils::decode(encoded));
    if (!tag) {
        return hadProfile;
    }

    auto normalized = ProfileComponent().normalize(CompoundTagVariant(std::move(*tag)));
    if (normalized) {
        ComponentStorage::set(stack, ProfileComponent::Id, std::move(*normalized));

        refreshRendererType(renderer);
        return true;
    }

    return hadProfile;
}

bool ProfileBindings::usesModel(InventoryItemRenderer const& renderer) {
    auto const& stack = renderer.mItemInstance.get();
    return ComponentStorage::has(stack, ProfileComponent::Id) && ProfileBehavior::isPlayerHead(stack);
}

void ProfileBindings::refreshRendererType(InventoryItemRenderer& renderer) {
    if (!usesModel(renderer)) return;

    renderer.mItemRenderType = ProfileBlockActorRenderType;
    // Profile images are not part of vanilla's id/aux GUI cache key.
    renderer.mCachedProperties->mCacheVersion = -1;
}

} // namespace companion
