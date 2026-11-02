#include "companion/component/behavior/Consumable/ConsumableEquipmentQuery.h"
#include "companion/interop/MolangEquipmentQuery.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/world/actor/RenderParams.h>

#include <atomic>
#include <cstdint>
#include <mutex>

namespace companion {

namespace {

void*            sTarget  = nullptr;
bool             sHooked  = false;
std::atomic_bool sEnabled = false;
std::mutex       sMutex;

} // namespace

LL_STATIC_HOOK(
    ConsumableEquipmentNameQueryHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTarget),
    MolangScriptArg const&,
    interop::MolangEquipmentQueryClosure* closure,
    RenderParams&                         params,
    std::vector<ExpressionNode> const&    arguments
) {
    auto const& native = origin(closure, params, arguments);
    if (!sEnabled.load()) {
        return native;
    }

    try {
        return ConsumableEquipmentQuery::project(params, arguments, native);
    } catch (...) {
        return native;
    }
}

ll::Expected<> enableConsumableEquipmentQuery() {
    std::lock_guard lock(sMutex);
    if (sHooked) {
        sEnabled.store(true);
        return {};
    }

    using namespace ll::memory_literals;

    // query.get_equipped_item_name registration -> invoker vtable -> .pdata
    // entry 0x221B950, client 26.51.1. No global query object is replaced.
    sTarget = "55 56 57 53 48 83 EC 38 48 8D 6C 24 30 48 C7 45 00 FE FF FF FF 4C 89 C3 48 89 D6 8B 05 ?? ?? ?? ??"_sig
                  .resolve();
    if (!sTarget) {
        return ll::makeStringError("Consumable equipment-name query signature not found");
    }

    if (ConsumableEquipmentNameQueryHook::hook() != 0) {
        ConsumableEquipmentNameQueryHook::unhook();

        sTarget = nullptr;
        return ll::makeStringError("Could not hook consumable equipment-name query");
    }

    sHooked = true;

    sEnabled.store(true);
    return {};
}

void disableConsumableEquipmentQuery() {
    std::lock_guard lock(sMutex);

    sEnabled.store(false);
    if (sHooked && ConsumableEquipmentNameQueryHook::unhook()) {
        sHooked = false;
        sTarget = nullptr;
    }
}

} // namespace companion
