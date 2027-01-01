#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/EnderpearlItem.h>
#include <mc/world/item/GoatHornItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ShieldItem.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

// The use/render scope owns the per-stack category for the whole native operation.

#define COMPANION_HOOK_COOLDOWN_CATEGORY(Type)                                                                         \
    LL_AUTO_TYPE_INSTANCE_HOOK(                                                                                        \
        Type##CustomCooldownCategoryHook,                                                                              \
        ll::memory::HookPriority::Normal,                                                                              \
        Type,                                                                                                          \
        &Type::$getCooldownCategory,                                                                                   \
        HashedString const&                                                                                            \
    ) {                                                                                                                \
        if (auto const* context = UseCooldownContext::find(this)) {                                                    \
            return context->getCooldown().getCategory();                                                               \
        }                                                                                                              \
        return origin();                                                                                               \
    }

COMPANION_HOOK_COOLDOWN_CATEGORY(Item)
COMPANION_HOOK_COOLDOWN_CATEGORY(ComponentItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(EnderpearlItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(GoatHornItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(IceBombItem)
COMPANION_HOOK_COOLDOWN_CATEGORY(ShieldItem)
#undef COMPANION_HOOK_COOLDOWN_CATEGORY

} // namespace companion
