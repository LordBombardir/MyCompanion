#include "companion/component/behavior/MaxStackSize/StackCapacity.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <ll/api/memory/Hook.h>
#include <mc/server/commands/CommandItem.h>
#include <mc/server/commands/CommandUtils.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>
#include <optional>
#include <vector>

namespace companion {

LL_AUTO_STATIC_HOOK(
    CommandCreateItemStacksHook,
    ll::memory::HookPriority::Normal,
    &CommandUtils::createItemStacks,
    std::vector<ItemStack>,
    ItemInstance const& item,
    int                 amount,
    int&                given
) {
    auto const limit = StackCapacity::getLimit(item);
    if (!limit || item.isNull()) return origin(item, amount, given);

    // Bedrock queries Item::getMaxStackSize directly when splitting the total.
    // Its single-stack fast path also copies the prototype count as-is.
    ItemInstance prototype(item);
    prototype.mCount = static_cast<uchar>(std::min<int>(item.mCount, *limit));

    ActiveItemStackGuard const guard(&prototype);
    return origin(prototype, amount, given);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    CommandItemCreateInstanceHook,
    ll::memory::HookPriority::Normal,
    CommandItem,
    static_cast<std::optional<ItemInstance> (CommandItem::*)(int, int, CommandOutput&, bool) const>(
        &CommandItem::createInstance
    ),
    std::optional<ItemInstance>,
    int            count,
    int            aux,
    CommandOutput& output,
    bool           requireExactAux
) {
    auto res = origin(count > 0 ? 1 : count, aux, output, requireExactAux);
    if (res.has_value() && count > 1) {
        res->mCount = static_cast<uchar>(std::clamp(count, 1, 99));
    }

    return res;
}

#ifdef LL_PLAT_C
LL_AUTO_TYPE_INSTANCE_HOOK(
    CommandItemCreateInstanceSingleArgHook,
    ll::memory::HookPriority::Normal,
    CommandItem,
    static_cast<ItemInstance (CommandItem::*)(int) const>(&CommandItem::createInstance),
    ItemInstance,
    int count
) {
    auto res = origin(count > 0 ? 1 : count);
    if (!res.isNull() && count > 1) {
        res.mCount = static_cast<uchar>(std::clamp(count, 1, 99));
    }

    return res;
}
#endif

} // namespace companion
