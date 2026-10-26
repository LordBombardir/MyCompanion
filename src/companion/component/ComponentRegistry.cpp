#include "companion/component/ComponentRegistry.h"

#include "companion/component/types/CustomNameComponent.h"
#include "companion/component/types/DamageComponent.h"
#include "companion/component/types/EnchantmentGlintOverrideComponent.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/ItemNameComponent.h"
#include "companion/component/types/LoreComponent.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/component/types/RarityComponent.h"
#include "companion/component/types/RepairCostComponent.h"
#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/component/types/UnbreakableComponent.h"
#include "companion/component/types/UseCooldownComponent.h"

namespace companion {

namespace {
constexpr std::string_view kMinecraftNamespace = "minecraft:";
constexpr std::string_view kCompanionNamespace = "mycompanion:";
} // namespace

ComponentRegistry& ComponentRegistry::getInstance() {
    static ComponentRegistry instance;
    return instance;
}

void ComponentRegistry::registerBuiltins() {
    // Stored in the mod's own tag.
    add<RarityComponent>();
    add<EnchantmentGlintOverrideComponent>();
    add<ItemNameComponent>();
    add<MaxStackSizeComponent>();
    add<MaxDamageComponent>();
    add<UnbreakableComponent>();
    add<UseCooldownComponent>();
    add<TooltipDisplayComponent>();
    add<GliderComponent>();
    add<EquippableComponent>();
    add<ProfileComponent>();

    // Stored in vanilla item data.
    add<CustomNameComponent>();
    add<LoreComponent>();
    add<RepairCostComponent>();
    add<DamageComponent>();
}

ItemComponent const* ComponentRegistry::find(std::string_view id) const {
    auto const normalized = normalizeId(id);
    if (!normalized) {
        return nullptr;
    }

    auto const it = mComponents.find(*normalized);
    return it == mComponents.end() ? nullptr : it->second.get();
}

std::optional<std::string_view> ComponentRegistry::normalizeId(std::string_view id) {
    if (id.starts_with(kMinecraftNamespace)) {
        id.remove_prefix(kMinecraftNamespace.size());
    } else if (id.starts_with(kCompanionNamespace)) {
        id.remove_prefix(kCompanionNamespace.size());
    } else if (id.find(':') != std::string_view::npos) {
        return std::nullopt;
    }

    if (id.empty()) {
        return std::nullopt;
    }

    return id;
}

} // namespace companion
