#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/actor/player/Inventory.h>
#include <mc/world/inventory/transaction/InventoryTransaction.h>
#include <mc/world/inventory/transaction/InventoryTransactionItemGroup.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

static thread_local ItemStack* sBalanceStack = nullptr;

// forceBalanceTransaction repeatedly obtains a one-item template for the current
// group, then calls Item::getMaxStackSize directly. Own the template until the
// transaction returns, updating it for each group rather than sharing one limit.
class LegacyTransactionStackContext final {
public:
    LegacyTransactionStackContext() : mPrevious(sBalanceStack), mGuard(&mStack) { sBalanceStack = &mStack; }
    ~LegacyTransactionStackContext() { sBalanceStack = mPrevious; }

    LegacyTransactionStackContext(LegacyTransactionStackContext const&)            = delete;
    LegacyTransactionStackContext& operator=(LegacyTransactionStackContext const&) = delete;

private:
    ItemStack            mStack;
    ItemStack*           mPrevious;
    ActiveItemStackGuard mGuard;
};

LL_AUTO_TYPE_INSTANCE_HOOK(
    InventoryTransactionForceBalanceHook,
    ll::memory::HookPriority::Normal,
    InventoryTransaction,
    &InventoryTransaction::forceBalanceTransaction,
    void
) {
    LegacyTransactionStackContext const context;
    origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    InventoryTransactionGroupGetItemInstanceHook,
    ll::memory::HookPriority::Normal,
    InventoryTransactionItemGroup,
    &InventoryTransactionItemGroup::getItemInstance,
    ItemStack
) {
    auto result = origin();
    if (sBalanceStack) {
        *sBalanceStack = result;
    }

    return result;
}

#ifdef LL_PLAT_C
LL_AUTO_TYPE_INSTANCE_HOOK(
    InventoryDropSlotHook,
    ll::memory::HookPriority::Normal,
    Inventory,
    &Inventory::dropSlot,
    void,
    int  slot,
    bool onlyClearContainer,
    bool dropAll,
    bool randomly
) {
    ItemStack const stack = getItem(slot);

    ActiveItemStackGuard const guard(&stack);
    origin(slot, onlyClearContainer, dropAll, randomly);
}
#endif

} // namespace companion
