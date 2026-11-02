#include "companion/component/types/FireworkExplosionComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/FireworkChargeItem.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_STATIC_HOOK(
    FireworkExplosionInitializationHook,
    ll::memory::HookPriority::Normal,
    &FireworkChargeItem::_initFireworkChargeItem,
    void,
    ItemStackBase&            item,
    FireworkChargeItem::Shape shape,
    std::vector<uchar>        colors,
    std::vector<uchar>        fadeColors,
    bool                      trail,
    bool                      flicker
) {
    auto const explosion = FireworkExplosionComponent::get(item);

    auto saved = explosion && item.mUserData ? std::make_unique<CompoundTag>(*item.mUserData) : nullptr;
    origin(item, shape, std::move(colors), std::move(fadeColors), trail, flicker);

    // Give/replaceitem initialize vanilla fireworks after addComponents and
    // replace the entire user tag. Preserve the explicit component patch.
    if (saved) {
        item.setUserData(std::move(saved));
        FireworkExplosionComponent{}.apply(item, explosion->toNbt());
    }
}

} // namespace companion
