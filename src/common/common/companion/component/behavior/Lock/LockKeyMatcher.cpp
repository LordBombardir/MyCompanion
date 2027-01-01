#include "companion/component/behavior/Lock/LockKeyMatcher.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/behavior/Lock/LockNbtPredicate.h"
#include "companion/component/structs/ItemPredicate.h"
#include "companion/component/types/CustomDataComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>

#include <algorithm>

namespace companion {

bool LockKeyMatcher::matches(ItemPredicate const& predicate, ItemStackBase const& key) noexcept {
    try {
        if (predicate.mItems) {
            auto const id = key.isNull() ? std::string{"minecraft:air"} : key.getTypeName();
            if (std::find(predicate.mItems->begin(), predicate.mItems->end(), id) == predicate.mItems->end()) {
                return false;
            }
        }

        if (predicate.mItemTag
            && (key.isNull() || !key.mItem || !key.mItem->hasTag(HashedString(*predicate.mItemTag)))) {
            return false;
        }

        int const count = key.isNull() ? 0 : key.mCount;
        if (predicate.mCount && (count < predicate.mCount->mMin || count > predicate.mCount->mMax)) {
            return false;
        }

        for (auto const& [id, expected] : predicate.mComponents.mTags) {
            auto const* component = ComponentRegistry::getInstance().find(id);
            if (!component || !component->matchesValue(key, expected)) {
                return false;
            }
        }

        if (predicate.mCustomData) {
            auto actual = CustomDataComponent::get(key);
            if (!actual || !LockNbtPredicate::matches(*predicate.mCustomData, *actual)) {
                return false;
            }
        }

        return true;
    } catch (...) {
        // Invalid persisted data/native reads cannot turn a locked container
        // into an unlocked one or unwind through block interaction dispatch.
        return false;
    }
}

} // namespace companion
