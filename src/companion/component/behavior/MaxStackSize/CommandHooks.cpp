#include <algorithm>
#include <cctype>
#include <ll/api/memory/Hook.h>
#include <mc/server/commands/CommandItem.h>
#include <mc/world/item/ItemInstance.h>
#include <optional>

namespace companion {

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
