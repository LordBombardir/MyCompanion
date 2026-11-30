#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/EnderpearlItem.h>
#include <mc/world/item/GoatHornItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ShieldItem.h>
#include <mc/world/item/components/ComponentItem.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
std::atomic_bool sEnabled{false};
}

// The use/render scope owns the per-stack category for the whole native operation.

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

#define COMPANION_HOOK_COOLDOWN_CATEGORY(Type)                                                                         \
    namespace {                                                                                                        \
    void* s##Type##Target = nullptr;                                                                                   \
    }                                                                                                                  \
    LL_STATIC_HOOK(                                                                                                    \
        Type##CustomCooldownCategoryHook,                                                                              \
        ll::memory::HookPriority::Normal,                                                                              \
        reinterpret_cast<std::uintptr_t>(s##Type##Target),                                                             \
        HashedString const&,                                                                                           \
        Type const& item                                                                                               \
    ) {                                                                                                                \
        if (sEnabled) {                                                                                                \
            if (auto const* context = UseCooldownContext::find(&item)) return context->getCooldown().getCategory();    \
        }                                                                                                              \
        return origin(item);                                                                                           \
    }

COMPANION_HOOK_COOLDOWN_CATEGORY(EnderpearlItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(GoatHornItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(IceBombItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(ShieldItem)
#undef COMPANION_HOOK_COOLDOWN_CATEGORY

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for these four getCooldownCategory overrides.
// The RIP displacements distinguish the leaf functions by their native category.
constexpr std::array kHooks{
    SignatureHook::bind<EnderpearlItemCustomCooldownCategoryHook>(
        "EnderpearlItem::getCooldownCategory",
#ifdef LL_PLAT_C
        "48 8D 05 99 7A E7 0A C3 CC CC CC CC"_sig,
#else
        "48 8D 05 79 03 37 0A C3 CC CC CC CC"_sig,
#endif
        sEnderpearlItemTarget
    ),
    SignatureHook::bind<GoatHornItemCustomCooldownCategoryHook>(
        "GoatHornItem::getCooldownCategory",
#ifdef LL_PLAT_C
        "48 8D 05 39 CA EE 10 C3 CC CC CC CC"_sig,
#else
        "48 8D 05 31 93 DB 0B C3 CC CC CC CC"_sig,
#endif
        sGoatHornItemTarget
    ),
    SignatureHook::bind<IceBombItemCustomCooldownCategoryHook>(
        "IceBombItem::getCooldownCategory",
#ifdef LL_PLAT_C
        "48 8D 05 A9 26 EE 10 C3 CC CC CC CC"_sig,
#else
        "48 8D 05 99 ED DA 0B C3 CC CC CC CC"_sig,
#endif
        sIceBombItemTarget
    ),
    SignatureHook::bind<ShieldItemCustomCooldownCategoryHook>(
        "ShieldItem::getCooldownCategory",
#ifdef LL_PLAT_C
        "48 8D 05 E1 0D 3F 0F C3 CC CC CC CC"_sig,
#else
        "48 8D 05 F9 4D 75 0A C3 CC CC CC CC"_sig,
#endif
        sShieldItemTarget
    ),
};
} // namespace

ll::Expected<> registerCooldownCategoryHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterCooldownCategoryHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
