#include "companion/component/behavior/Compostable/CompostableBehavior.h"
#include "companion/component/types/CompostableComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/block/ComposterBlock.h>

#include <array>
#include <atomic>

namespace companion {

namespace {
void*            sAddItemsTarget = nullptr;
std::atomic_bool sAddItemsEnabled{false};
} // namespace

LL_AUTO_TYPE_STATIC_HOOK(
    CompostableFillChanceHook,
    ll::memory::HookPriority::Normal,
    ComposterBlock,
    &ComposterBlock::getFillChance,
    schar,
    ItemStackBase const& item
) {
    return CompostableComponent::get(item) ? 100 : origin(item);
}

LL_STATIC_HOOK(
    CompostableAddItemsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sAddItemsTarget),
    int,
    ItemStack const& item,
    int              amount,
    BlockSource&     region,
    Block const&     block,
    BlockPos const&  pos
) {
    if (!sAddItemsEnabled) return origin(item, amount, region, block, pos);

    auto const result = CompostableBehavior::addItems(
        item,
        amount,
        region,
        block,
        pos,
        [](auto const& stack, int count, auto& source, auto const& state, auto const& position) {
            return origin(stack, count, source, state, position);
        }
    );

    return result ? *result : origin(item, amount, region, block, pos);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for ComposterBlock::addItems(ItemStack const&, int, BlockSource&, Block const&, BlockPos const&).
constexpr std::array kHooks{SignatureHook::bind<CompostableAddItemsHook>(
    "ComposterBlock::addItems",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC D8 00 00 00 48 8D AC 24 80 00 00 00 0F 29 75 40 48 C7 45 38 FE FF FF FF 49 8B 41 68"_sig,
    sAddItemsTarget
)};
} // namespace

ll::Expected<> registerCompostableHooks() {
    if (sAddItemsEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sAddItemsEnabled = true;
    return {};
}

void unregisterCompostableHooks() {
    sAddItemsEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
