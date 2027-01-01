#include "companion/component/behavior/ItemModel/ItemModelGuiContext.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/ItemModel/ItemModelGuiBindings.h"
#include "companion/component/types/ItemModelComponent.h"
#include "companion/component/util/Base64Utils.h"

#include <ll/api/utils/Base64Utils.h>
#include <mc/client/gui/screens/ItemRendererData.h>

namespace companion {

// This tag belongs only to the renderer's disposable stack, never to inventory
// or network items. Exact payload comparison also handles reused GUI controls.
static constexpr std::string_view PayloadTag = "mycompanion:gui_visual_payload";

static bool hasPayload(ItemStackBase const& item, std::string const& carrier) {
    if (!item.mUserData) return false;

    auto const found = item.mUserData->mTags.find(PayloadTag);
    return found != item.mUserData->mTags.end() && found->second.is_string()
        && found->second.get<StringTag>() == carrier;
}

static void invalidate(InventoryItemRenderer& renderer, PropertyBag const& bag) {
    // Native _update skips property reads when versions are equal. Giving both
    // sides -1 made the first update skip id/aux and leave an invisible item.
    renderer.mCachedProperties->mCacheVersion = bag.mChangeVersion == -1 ? 0 : -1;
}

static std::optional<ItemStack> decode(std::string const& value) {
    constexpr std::string_view Prefix = "companion:item_visual:v1:";
    if (!value.starts_with(Prefix)) return std::nullopt;

    auto encoded = std::string_view(value).substr(Prefix.size());
    if (encoded.size() > 2 * 1024 * 1024 || !Base64Utils::isValid(encoded)) return std::nullopt;

    auto tag = CompoundTag::fromBinaryNbt(ll::base64_utils::decode(encoded));
    if (!tag) return std::nullopt;

    auto item = ItemStack::fromTag(*tag);
    return item.isNull() ? std::nullopt : std::optional<ItemStack>{item};
}

static void setNativeProperties(Json::Value& json, ItemRendererData const& data) {
    json["#item_id_aux"]                    = data.itemIdAux;
    json["#charged_item"]                   = data.chargedItem;
    json["#item_custom_color"]              = data.itemCustomColor;
    json["#item_pickup_time"]               = data.itemPickupTime;
    json["#show_item_pickup"]               = data.showItemPickup;
    json["#armor_trim_material"]            = data.armorTrimMaterial.get();
    json["#banner_patterns"]                = data.bannerPatterns.get();
    json["#banner_colors"]                  = data.bannerColors.get();
    json["#banner_type"]                    = data.bannerType;
    json["#decorated_pot_sherds"]           = data.decoratedPotSherds.get();
    json["#serialized_actor_pose"]          = data.serializedActorPose;
    json["#shield_is_active"]               = data.shieldIsActive;
    json["#shield_base_color"]              = data.shieldBaseColor;
    json["#shield_base_color_hovered"]      = data.shieldBaseColorHovered;
    json["#item_lodestone_tracking_handle"] = data.itemLoadstoneTrackingHandle;
    json["#show_bundle_open_front"]         = data.showBundleOpenFront;
    json["#show_bundle_open_back"]          = data.showBundleOpenBack;
}

ItemModelGuiContext::ItemModelGuiContext(
    InventoryItemRenderer&                   renderer,
    InventoryItemRenderer::UpdateData const& data,
    NativeBindings                           nativeBindings
)
: mData(data) {
    if (!ItemModelGuiBindings::hasPayload(data.mOwnerPropertyBag)) {
        auto& item = renderer.mItemInstance.get();
        if (item.mUserData && item.mUserData->mTags.contains(PayloadTag)) {
            // A reused slot lost its projection, even if its native id is equal.
            item.mUserData.reset();
            if (data.mOwnerPropertyBag) invalidate(renderer, *data.mOwnerPropertyBag);
        }

        return;
    }

    mCarrier = ItemModelGuiBindings::read(data.mOwnerPropertyBag);
    try {
        mBag.emplace(*data.mOwnerPropertyBag);

        // The carrier is not a native banner-pattern string. Never give it to
        // Bedrock's special-item parsers, even if validation below fails.
        (*mBag->mJsonValue)["#banner_patterns"] = "";
        mData.mOwnerPropertyBag                 = &*mBag;

        ItemRendererData native{};
        if (hasPayload(renderer.mItemInstance.get(), mCarrier)) {
            // Native bindings preserve banner/shield/etc. fields. Reuse the
            // prepared view without decoding NBT or invalidating a stable slot.
            nativeBindings(native, renderer.mItemInstance.get());

            setNativeProperties(mBag->mJsonValue.get(), native);
            if (renderer.mCachedProperties->mCacheVersion != mBag->mChangeVersion) {
                // A native property refresh can replace special-item NBT.
                // Retain the prepared view only for that refresh, not each frame.
                mOriginal.emplace(renderer.mItemInstance.get());
                mProjection = std::make_unique<ItemModelProjection>(*mOriginal);
            }

            return;
        }

        invalidate(renderer, *mBag);

        mOriginal = decode(mCarrier);
        if (!mOriginal) {
            renderer.mItemInstance->mUserData.reset();
            return;
        }

        mProjection = std::make_unique<ItemModelProjection>(*mOriginal);

        nativeBindings(native, mProjection->base(*mOriginal));
        setNativeProperties(mBag->mJsonValue.get(), native);
    } catch (...) {
        mProjection.reset();
        mOriginal.reset();
    }
}

bool ItemModelGuiContext::restore(InventoryItemRenderer& renderer) const {
    if (!mOriginal || !mProjection) return false;

    auto const& source = mProjection->base(*mOriginal);
    if (source.mUserData) {
        renderer.mItemInstance->setUserData(std::make_unique<CompoundTag>(*source.mUserData));
    } else {
        renderer.mItemInstance->mUserData.reset();
    }

    if (ItemModelComponent::get(*mOriginal)) {
        // Mark the renderer-only view with its resolved identity. This keeps it
        // out of vanilla's id-only batch cache without recursively projecting it.
        ComponentStorage::set(
            renderer.mItemInstance.get(),
            ItemModelComponent::Id,
            StringTag{renderer.mItemInstance->getTypeName()}
        );
    }

    renderer.mItemInstance->mCount = source.mCount;
    if (!renderer.mItemInstance->mUserData) {
        renderer.mItemInstance->mUserData = std::make_unique<CompoundTag>();
    }

    (*renderer.mItemInstance->mUserData)[PayloadTag] = mCarrier;
    return true;
}

} // namespace companion
