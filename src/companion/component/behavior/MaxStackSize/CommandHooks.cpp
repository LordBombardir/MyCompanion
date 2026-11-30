#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/behavior/MaxStackSize/StackCapacity.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <ll/api/memory/Hook.h>
#include <mc/server/commands/CommandItem.h>
#include <mc/server/commands/CommandUtils.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>
#include <optional>
#include <vector>

namespace companion {
namespace {
void*            sCreationTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    CommandCreateItemStacksHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCreationTarget),
    std::vector<ItemStack>,
    ItemInstance const& item,
    int                 amount,
    int&                given
) {
    if (!sEnabled) return origin(item, amount, given);
    auto const limit = StackCapacity::getLimit(item);
    if (!limit || item.isNull()) return origin(item, amount, given);

    // Bedrock queries Item::getMaxStackSize directly when splitting the total.
    // Its single-stack fast path also copies the prototype count as-is.
    ItemInstance prototype(item);
    prototype.mCount = static_cast<uchar>(std::min<int>(item.mCount, *limit));

    ActiveItemStackGuard const guard(&prototype);
    return origin(prototype, amount, given);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for CommandUtils::createItemStacks.
constexpr std::array kHooks{SignatureHook::bind<CommandCreateItemStacksHook>(
    "CommandUtils::createItemStacks",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 78 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 F0 00 00 00 FE FF FF FF 4C 89 CB 45 89 C6"_sig,
    sCreationTarget
)};
} // namespace

ll::Expected<> registerStackCreationHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterStackCreationHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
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

} // namespace companion
