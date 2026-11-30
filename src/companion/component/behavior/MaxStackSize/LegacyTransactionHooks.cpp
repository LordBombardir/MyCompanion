#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/actor/player/Inventory.h>
#include <mc/world/inventory/transaction/InventoryTransaction.h>
#include <mc/world/inventory/transaction/InventoryTransactionItemGroup.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

thread_local ItemStack* sBalanceStack = nullptr;
void*                   sBalanceTarget   = nullptr;
void*                   sGroupItemTarget = nullptr;
#ifdef LL_PLAT_C
void*                   sDropSlotTarget = nullptr;
#endif
std::atomic_bool        sEnabled{false};

// forceBalanceTransaction repeatedly obtains a one-item template for the current
// group, then calls Item::getMaxStackSize directly. Own the template until the
// transaction returns, updating it for each group rather than sharing one limit.
class TransactionStackContext final {
public:
    TransactionStackContext() : mPrevious(sBalanceStack), mGuard(&mStack) { sBalanceStack = &mStack; }
    ~TransactionStackContext() { sBalanceStack = mPrevious; }

    TransactionStackContext(TransactionStackContext const&)            = delete;
    TransactionStackContext& operator=(TransactionStackContext const&) = delete;

private:
    ItemStack            mStack;
    ItemStack*           mPrevious;
    ActiveItemStackGuard mGuard;
};

} // namespace

LL_STATIC_HOOK(
    InventoryTransactionForceBalanceHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBalanceTarget),
    void,
    InventoryTransaction& transaction
) {
    if (!sEnabled) return origin(transaction);
    TransactionStackContext const context;
    origin(transaction);
}

LL_STATIC_HOOK(
    InventoryTransactionGroupGetItemInstanceHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sGroupItemTarget),
    ItemStack*,
    InventoryTransactionItemGroup const& group,
    ItemStack*                           storage
) {
    auto* result = origin(group, storage);
    if (sBalanceStack) {
        *sBalanceStack = *result;
    }

    return result;
}

#ifdef LL_PLAT_C
LL_STATIC_HOOK(
    InventoryDropSlotHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDropSlotTarget),
    void,
    Inventory& inventory,
    int        slot,
    bool       onlyClearContainer,
    bool       dropAll,
    bool       randomly
) {
    ItemStack const stack = inventory.getItem(slot);

    ActiveItemStackGuard const guard(&stack);
    origin(inventory, slot, onlyClearContainer, dropAll, randomly);
}
#endif

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for forceBalanceTransaction and the item-group stack accessor.
constexpr std::array kHooks{
    SignatureHook::bind<InventoryTransactionForceBalanceHook>(
        "InventoryTransaction::forceBalanceTransaction",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 70 02 00 00 FE FF FF FF 48 89 8D 68 02 00 00"_sig,
        sBalanceTarget
    ),
    SignatureHook::bind<InventoryTransactionGroupGetItemInstanceHook>(
        "InventoryTransactionItemGroup::getItemInstance",
        "55 41 56 56 57 53 48 81 EC F0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 68 FE FF FF FF 49 89 D6"_sig,
        sGroupItemTarget
    ),
#ifdef LL_PLAT_C
    // TODO: Request MCAPI for Inventory::dropSlot on the client.
    SignatureHook::bind<InventoryDropSlotHook>(
        "Inventory::dropSlot",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 85 D2"_sig,
        sDropSlotTarget
    ),
#endif
};
} // namespace

ll::Expected<> registerLegacyTransactionHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterLegacyTransactionHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
