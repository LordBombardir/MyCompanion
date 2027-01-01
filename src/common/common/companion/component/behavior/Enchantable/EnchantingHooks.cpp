#include "companion/component/behavior/Enchantable/EnchantableContext.h"
#include "companion/component/behavior/Enchantable/EnchantableRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/containers/managers/models/EnchantingContainerManagerModel.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/item/enchanting/ItemEnchants.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    EnchantableRecalculateOptionsHook,
    ll::memory::HookPriority::Normal,
    EnchantingContainerManagerModel,
    &EnchantingContainerManagerModel::recalculateOptions,
    void
) {
    EnchantableContext const context(getSlot(0));
    origin();
}

LL_AUTO_STATIC_HOOK(
    EnchantableCostsHook,
    ll::memory::HookPriority::Normal,
    &EnchantUtils::getEnchantCosts,
    std::vector<int>,
    IRandom&             random,
    ItemStackBase const& stack,
    int                  bookcases
) {
    EnchantableContext const context(stack);
    return origin(random, stack, bookcases);
}

LL_AUTO_STATIC_HOOK(
    EnchantableRandomEnchantHook,
    ll::memory::HookPriority::Normal,
    &EnchantUtils::randomlyEnchant,
    void,
    IRandom&       random,
    ItemStackBase& stack,
    int            cost,
    int            valueBuff,
    bool           treasure
) {
    EnchantableContext const context(stack);
    origin(random, stack, cost, valueBuff, treasure);
}

LL_AUTO_STATIC_HOOK(
    EnchantableSelectEnchantmentsHook,
    ll::memory::HookPriority::Normal,
    &EnchantUtils::selectEnchantments,
    ItemEnchants,
    IRandom&    random,
    Item const* item,
    int         cost,
    int         valueBuff,
    bool        treasure
) {
    if (auto value = EnchantableContext::value(item)) {
        // Native adds these signed ints before testing positivity. Preserve the
        // zero/negative rejection and saturate a positive bonus without overflow.
        auto const effective =
            std::clamp<std::int64_t>(static_cast<std::int64_t>(*value) + valueBuff, 0, std::numeric_limits<int>::max());
        valueBuff = static_cast<int>(effective - *value);
    }

    return origin(random, item, cost, valueBuff, treasure);
}

} // namespace companion
