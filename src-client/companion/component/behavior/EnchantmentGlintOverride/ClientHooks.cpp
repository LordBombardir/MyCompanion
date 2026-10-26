#include "companion/component/types/EnchantmentGlintOverrideComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetIdAuxEnchantedHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getIdAuxEnchanted,
    int
) {
    int const idAux = origin();
    if (auto const glint = EnchantmentGlintOverrideComponent::get(*this)) {
        return *glint ? (idAux | 0x8000) : (idAux & ~0x8000);
    }

    return idAux;
}

} // namespace companion
