#include "companion/component/ComponentRegistry.h"

#include "companion/component/types/CompostableComponent.h"
#include "companion/component/types/ConsumableComponent.h"
#include "companion/component/types/ContainerComponent.h"
#include "companion/component/types/ContainerLootComponent.h"
#include "companion/component/types/CookingFuelComponent.h"
#include "companion/component/types/CustomDataComponent.h"
#include "companion/component/types/CustomModelDataComponent.h"
#include "companion/component/types/CustomNameComponent.h"
#include "companion/component/types/DamageComponent.h"
#include "companion/component/types/DamageResistantComponent.h"
#include "companion/component/types/DamageTypeComponent.h"
#include "companion/component/types/DeathProtectionComponent.h"
#include "companion/component/types/DyeComponent.h"
#include "companion/component/types/DyedColorComponent.h"
#include "companion/component/types/EnchantableComponent.h"
#include "companion/component/types/EnchantmentGlintOverrideComponent.h"
#include "companion/component/types/EnchantmentsComponent.h"
#include "companion/component/types/EntityDataComponent.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/FireworkExplosionComponent.h"
#include "companion/component/types/FireworksComponent.h"
#include "companion/component/types/FoodComponent.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/InstrumentComponent.h"
#include "companion/component/types/InteractAnimationComponent.h"
#include "companion/component/types/ItemModelComponent.h"
#include "companion/component/types/ItemNameComponent.h"
#include "companion/component/types/JukeboxPlayableComponent.h"
#include "companion/component/types/KineticWeaponComponent.h"
#include "companion/component/types/LockComponent.h"
#include "companion/component/types/LodestoneTrackerComponent.h"
#include "companion/component/types/LoreComponent.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/component/types/RarityComponent.h"
#include "companion/component/types/RepairCostComponent.h"
#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/component/types/UnbreakableComponent.h"
#include "companion/component/types/UseCooldownComponent.h"
#include "companion/component/util/Identifier.h"

#include <mc/world/item/ItemLockHelper.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/block/BlockType.h>

#include <fmt/format.h>

namespace companion {

static constexpr std::string_view MinecraftNamespace = "minecraft:";
static constexpr std::string_view CompanionNamespace = "mycompanion:";

static void
appendBlockFilter(CompoundTag& components, std::string_view id, std::vector<BlockType const*> const& blocks) {
    if (blocks.empty()) return;

    auto names = CompoundTagVariant::array();
    for (auto const* block : blocks) {
        if (block) names.push_back(StringTag{block->getTypeName()});
    }

    CompoundTag filter;
    filter["blocks"] = std::move(names);
    components[id]   = std::move(filter);
}

ComponentRegistry& ComponentRegistry::getInstance() {
    static ComponentRegistry instance;
    return instance;
}

ItemComponent& ComponentRegistry::addComponentInternal(std::unique_ptr<ItemComponent> component) {
    auto const  normalized = normalizeId(component->getId());
    std::string key{normalized.value_or(component->getId())};

    std::vector<std::uint64_t> staleTokens;
    for (auto const& [token, registeredKey] : mCustomTokens) {
        if (registeredKey == key) {
            staleTokens.push_back(token);
        }
    }

    for (auto const token : staleTokens) {
        mCustomTokens.erase(token);
    }

    auto& stored = mComponents[key];
    stored       = std::move(component);
    return *stored;
}

void ComponentRegistry::registerBuiltins() {
    if (mBuiltinsRegistered) {
        return;
    }

    mBuiltinsRegistered = true;

    // Stored in the mod's own tag.
    addBuiltin<RarityComponent>();
    addBuiltin<EnchantmentGlintOverrideComponent>();
    addBuiltin<ItemNameComponent>();
    addBuiltin<MaxStackSizeComponent>();
    addBuiltin<MaxDamageComponent>();
    addBuiltin<UnbreakableComponent>();
    addBuiltin<UseCooldownComponent>();
    addBuiltin<TooltipDisplayComponent>();
    addBuiltin<GliderComponent>();
    addBuiltin<EquippableComponent>();
    addBuiltin<ProfileComponent>();
    addBuiltin<CustomDataComponent>();
    addBuiltin<DyedColorComponent>();
    addBuiltin<EnchantmentsComponent>();
    addBuiltin<EnchantableComponent>();
    addBuiltin<FireworkExplosionComponent>();
    addBuiltin<FireworksComponent>();
    addBuiltin<ContainerComponent>();
    addBuiltin<ContainerLootComponent>();
    addBuiltin<DamageResistantComponent>();
    addBuiltin<DamageTypeComponent>();
    addBuiltin<DeathProtectionComponent>();
    addBuiltin<DyeComponent>();
    addBuiltin<CompostableComponent>();
    addBuiltin<CookingFuelComponent>();
    addBuiltin<FoodComponent>();
    addBuiltin<ConsumableComponent>();
    addBuiltin<InstrumentComponent>();
    addBuiltin<JukeboxPlayableComponent>();
    addBuiltin<KineticWeaponComponent>();
    addBuiltin<CustomModelDataComponent>();
    addBuiltin<ItemModelComponent>();
    addBuiltin<LockComponent>();
    addBuiltin<EntityDataComponent>();
    addBuiltin<LodestoneTrackerComponent>();
    addBuiltin<InteractAnimationComponent>();

    // Stored in vanilla item data.
    addBuiltin<CustomNameComponent>();
    addBuiltin<LoreComponent>();
    addBuiltin<RepairCostComponent>();
    addBuiltin<DamageComponent>();
}

ll::Expected<std::uint64_t> ComponentRegistry::registerCustom(std::unique_ptr<ItemComponent> component) {
    if (!component) {
        return ll::makeStringError("Component must not be null");
    }

    auto const normalized = normalizeId(component->getId());
    if (!normalized) {
        return ll::makeStringError(fmt::format("Invalid component id: '{}'", component->getId()));
    }

    std::string key{*normalized};
    if (mComponents.contains(key)) {
        return ll::makeStringError(fmt::format("Component already registered: '{}'", key));
    }

    std::uint64_t const token = mNextCustomToken++;
    mComponents.emplace(key, std::move(component));
    mCustomTokens.emplace(token, std::move(key));

    return token;
}

bool ComponentRegistry::unregisterCustom(std::uint64_t token) {
    if (token == 0) {
        return false;
    }

    auto const it = mCustomTokens.find(token);
    if (it == mCustomTokens.end()) {
        return false;
    }

    mComponents.erase(it->second);
    mCustomTokens.erase(it);

    return true;
}

ItemComponent const* ComponentRegistry::find(std::string_view id) const {
    auto const normalized = normalizeId(id);
    if (!normalized) {
        return nullptr;
    }

    auto const it = mComponents.find(*normalized);
    return it == mComponents.end() ? nullptr : it->second.get();
}

std::vector<std::string> ComponentRegistry::listIds() const {
    std::vector<std::string> ids;
    ids.reserve(mComponents.size());

    for (auto const& [id, component] : mComponents) {
        ids.push_back(id);
    }

    return ids;
}

bool ComponentRegistry::isBuiltin(std::string_view id) const {
    auto const normalized = normalizeId(id);
    if (!normalized) {
        return false;
    }

    return mBuiltinIds.contains(std::string{*normalized});
}

CompoundTag ComponentRegistry::readStack(ItemStackBase const& stack) const {
    CompoundTag result;
    for (auto const& [id, component] : mComponents) {
        if (auto value = component->readValue(stack)) {
            std::string const key = id.find(':') != std::string::npos ? id : ("minecraft:" + id);
            result[key]           = std::move(*value);
        }
    }

    appendBlockFilter(result, "minecraft:can_place_on", stack.mCanPlaceOn);
    appendBlockFilter(result, "minecraft:can_destroy", stack.mCanDestroy);

    auto const lockMode = ItemLockHelper::getItemLockMode(stack);
    if (lockMode == ItemLockMode::LockInSlot || lockMode == ItemLockMode::LockInInventory) {
        CompoundTag lock;
        lock["mode"] = std::string{lockMode == ItemLockMode::LockInSlot ? "lock_in_slot" : "lock_in_inventory"};

        result["minecraft:item_lock"] = std::move(lock);
    }

    if (ItemLockHelper::shouldKeepOnDeath(stack)) {
        result["minecraft:keep_on_death"] = CompoundTagVariant::object();
    }

    return result;
}

std::optional<std::string_view> ComponentRegistry::normalizeId(std::string_view id) {
    if (id.starts_with(MinecraftNamespace)) {
        id.remove_prefix(MinecraftNamespace.size());
        if (id.empty() || id.find(':') != std::string_view::npos || !Identifier::isValid(id)) {
            return std::nullopt;
        }

        return id;
    }

    if (id.starts_with(CompanionNamespace)) {
        id.remove_prefix(CompanionNamespace.size());
        if (id.empty() || id.find(':') != std::string_view::npos || !Identifier::isValid(id)) {
            return std::nullopt;
        }

        return id;
    }

    if (!Identifier::isValid(id)) {
        return std::nullopt;
    }

    return id;
}

} // namespace companion
