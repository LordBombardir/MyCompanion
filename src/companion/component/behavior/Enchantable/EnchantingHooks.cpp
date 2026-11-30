#include "companion/component/behavior/Enchantable/EnchantableContext.h"
#include "companion/component/behavior/Enchantable/EnchantableRuntime.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/containers/managers/models/EnchantingContainerManagerModel.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/item/enchanting/ItemEnchants.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <vector>

namespace companion {
namespace {
void* sSelectionTarget = nullptr;
}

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

LL_STATIC_HOOK(
    EnchantableSelectEnchantmentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSelectionTarget),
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

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for EnchantUtils::selectEnchantments.
constexpr std::array kHooks{SignatureHook::bind<EnchantableSelectEnchantmentsHook>(
    "EnchantUtils::selectEnchantments",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC C8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 40 FE FF FF FF 48 89 55 38"_sig,
    sSelectionTarget
)};
} // namespace

ll::Expected<> registerEnchantableSelectionHook() { return installSignatureHooks(kHooks); }
void           unregisterEnchantableSelectionHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
