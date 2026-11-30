#include "companion/component/ComponentRegistry.h"
#include <ll/api/memory/Signature.h>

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

#include <mc/world/item/ItemLockHelper.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/block/BlockType.h>

namespace companion {

namespace {
constexpr std::string_view kMinecraftNamespace = "minecraft:";
constexpr std::string_view kCompanionNamespace = "mycompanion:";

void appendBlockFilter(CompoundTag& components, std::string_view id, std::vector<BlockType const*> const& blocks) {
    if (blocks.empty()) return;

    auto names = CompoundTagVariant::array();
    for (auto const* block : blocks) {
        if (block) names.push_back(StringTag{block->getTypeName()});
    }
    CompoundTag filter;
    filter["blocks"] = std::move(names);
    components[id]   = std::move(filter);
}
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
    add<CustomDataComponent>();
    add<DyedColorComponent>();
    add<EnchantmentsComponent>();
    add<EnchantableComponent>();
    add<FireworkExplosionComponent>();
    add<FireworksComponent>();
    add<ContainerComponent>();
    add<ContainerLootComponent>();
    add<DamageResistantComponent>();
    add<DamageTypeComponent>();
    add<DeathProtectionComponent>();
    add<DyeComponent>();
    add<CompostableComponent>();
    add<CookingFuelComponent>();
    add<FoodComponent>();
    add<ConsumableComponent>();
    add<InstrumentComponent>();
    add<JukeboxPlayableComponent>();
    add<KineticWeaponComponent>();
    add<CustomModelDataComponent>();
    add<ItemModelComponent>();
    add<LockComponent>();
    add<EntityDataComponent>();
    add<LodestoneTrackerComponent>();
    add<InteractAnimationComponent>();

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

CompoundTag ComponentRegistry::readStack(ItemStackBase const& stack) const {
    CompoundTag result;
    for (auto const& [id, component] : mComponents) {
        if (auto value = component->readValue(stack)) {
            result["minecraft:" + id] = std::move(*value);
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

    using namespace ll::memory_literals;
    using KeepOnDeath = bool (*)(ItemStackBase const&);
    // TODO: Request MCAPI for ItemLockHelper::shouldKeepOnDeath(ItemStackBase const&).
    static auto const keepOnDeath = reinterpret_cast<KeepOnDeath>(
        "56 57 48 83 EC 38 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 30 48 8B 71 10 48 85 F6 74 ?? 48 8D 3D ?? ?? ?? ?? 48 89 7C 24 20 48 C7 44 24 28 17 00 00 00"_sig
            .resolve()
    );
    if (keepOnDeath && keepOnDeath(stack)) {
        result["minecraft:keep_on_death"] = CompoundTagVariant::object();
    }

    return result;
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
