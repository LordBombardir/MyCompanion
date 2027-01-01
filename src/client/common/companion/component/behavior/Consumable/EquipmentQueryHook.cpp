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

static void*            sEquipmentQueryTarget  = nullptr;
static bool             sEquipmentQueryHooked  = false;
static std::atomic_bool sEquipmentQueryEnabled = false;
static std::mutex       sEquipmentQueryMutex;

LL_STATIC_HOOK(
    ConsumableEquipmentNameQueryHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sEquipmentQueryTarget),
    MolangScriptArg const&,
    interop::MolangEquipmentQueryClosure* closure,
    RenderParams&                         params,
    std::vector<ExpressionNode> const&    arguments
) {
    auto const& native = origin(closure, params, arguments);
    if (!sEquipmentQueryEnabled.load()) {
        return native;
    }

    try {
        return ConsumableEquipmentQuery::project(params, arguments, native);
    } catch (...) {
        return native;
    }
}

ll::Expected<> enableConsumableEquipmentQuery() {
    std::lock_guard lock(sEquipmentQueryMutex);
    if (sEquipmentQueryHooked) {
        sEquipmentQueryEnabled.store(true);
        return {};
    }

    using namespace ll::memory_literals;

    // TODO: Request a typed MoLang hook for query.get_equipped_item_name.
    sEquipmentQueryTarget =
        "55 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 C7 48 89 D6 8B 05 ?? ?? ?? ?? 65 48 8B 0C 25 58 00 00 00"_sig
            .resolve();
    if (!sEquipmentQueryTarget) {
        return ll::makeStringError("Consumable equipment-name query signature not found");
    }

    if (ConsumableEquipmentNameQueryHook::hook() != 0) {
        ConsumableEquipmentNameQueryHook::unhook();

        sEquipmentQueryTarget = nullptr;
        return ll::makeStringError("Could not hook consumable equipment-name query");
    }

    sEquipmentQueryHooked = true;

    sEquipmentQueryEnabled.store(true);
    return {};
}

void disableConsumableEquipmentQuery() {
    std::lock_guard lock(sEquipmentQueryMutex);

    sEquipmentQueryEnabled.store(false);
    if (sEquipmentQueryHooked && ConsumableEquipmentNameQueryHook::unhook()) {
        sEquipmentQueryHooked = false;
        sEquipmentQueryTarget = nullptr;
    }
}

} // namespace companion
