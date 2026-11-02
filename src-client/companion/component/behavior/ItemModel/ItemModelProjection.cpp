#include "companion/component/behavior/ItemModel/ItemModelProjection.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/types/ItemModelComponent.h"

#include <mc/world/item/ItemInstance.h>

namespace companion {

ItemModelProjection::ItemModelProjection(ItemStackBase const& original) {
    try {
        auto const model = ItemModelComponent::get(original);
        if (model && !original.isNull() && *model != original.getTypeName()) {
            mProjected.emplace();
            mProjected->reinit(*model, 1, 0);

            mMissing = mProjected->isNull();
            // Bedrock has no Java missing-model object. Its native update block
            // supplies an explicit visible placeholder for unknown item models.
            if (mMissing) mProjected->reinit("minecraft:info_update", 1, 0);
            if (mProjected->isNull()) {
                mProjected.reset();
            } else {
                if (original.mUserData) mProjected->setUserData(std::make_unique<CompoundTag>(*original.mUserData));
                ComponentStorage::remove(*mProjected, ItemModelComponent::kId);
                if (mProjected->mUserData) {
                    // read() also accepts legacy root aliases. Remove them only
                    // from the disposable view to avoid projecting it repeatedly.
                    mProjected->mUserData->mTags.erase("item_model");
                    mProjected->mUserData->mTags.erase("minecraft:item_model");
                }

                mProjected->mCount       = original.mCount;
                mProjected->mShowPickUp  = original.mShowPickUp;
                mProjected->mWasPickedUp = original.mWasPickedUp;
                mProjected->mPickupTime  = original.mPickupTime;
                if (original.mChargedItem) {
                    mProjected->mChargedItem = std::make_unique<ItemInstance>(*original.mChargedItem);
                }
            }
        }
    } catch (...) {
        mProjected.reset();
        mMissing = false;
    }

    mContext.emplace(original, base(original));
}

ItemStack const& ItemModelProjection::stack(ItemStack const& original) const {
    return mProjected ? *mProjected : original;
}

ItemStackBase const& ItemModelProjection::base(ItemStackBase const& original) const {
    return mProjected ? static_cast<ItemStackBase const&>(*mProjected) : original;
}

} // namespace companion
