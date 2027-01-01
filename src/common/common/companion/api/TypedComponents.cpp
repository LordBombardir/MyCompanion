#include "companion/api/ItemComponents.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/ItemName/ItemNameBehavior.h"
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
#include "companion/component/util/DamageCauseId.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/SoundEventNbt.h"
#include "companion/core/ApiInternal.h"

#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/FloatTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/deps/nbt/ListTag.h>
#include <mc/deps/nbt/StringTag.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion::api {

static ll::Expected<void> dropBoolResult(ll::Expected<bool> result) {
    if (!result) {
        return ll::forwardError(result.error());
    }

    return {};
}

static ll::Expected<void>
setEncodedComponent(ItemStackBase& stack, std::string_view id, ll::Expected<CompoundTagVariant> encoded) {
    if (!encoded) {
        return ll::forwardError(encoded.error());
    }

    return setComponentNbt(stack, id, *encoded);
}

static CompoundTag collectContainerItemComponents(ItemStackBase const& item) {
    auto const& registry = ComponentRegistry::getInstance();
    CompoundTag components;

    if (auto const* stored = ComponentStorage::getAll(item)) {
        for (auto const& [key, value] : stored->mTags) {
            if (registry.contains(key)) {
                components[key] = value;
            }
        }
    }

    auto addNativeIfMissing = [&](std::string_view id, CompoundTagVariant value) {
        std::string const key{id};
        if (!components.mTags.contains(key)) {
            components[key] = std::move(value);
        }
    };

    if (auto name = getCustomName(item)) {
        addNativeIfMissing(CustomNameComponent::Id, CompoundTagVariant{StringTag{std::move(*name)}});
    }

    auto loreLines = item.getCustomLore();
    if (!loreLines.empty()) {
        CompoundTagVariant list = CompoundTagVariant::array();
        for (auto& line : loreLines) {
            list.push_back(StringTag{std::move(line)});
        }

        addNativeIfMissing(LoreComponent::Id, std::move(list));
    }

    if (item.mUserData) {
        if (item.mUserData->contains("Damage")) {
            int const dmg = static_cast<int>(item.getDamageValue());
            if (dmg != 0) {
                addNativeIfMissing(DamageComponent::Id, CompoundTagVariant{IntTag{dmg}});
            }
        }

        int const repairCost = item.getBaseRepairCost();
        if (repairCost != 0) {
            addNativeIfMissing(RepairCostComponent::Id, CompoundTagVariant{IntTag{repairCost}});
        }

        if (item.mUserData->contains("ench") && !components.mTags.contains(std::string{EnchantmentsComponent::Id})) {
            if (auto const* comp = registry.find(EnchantmentsComponent::Id)) {
                if (auto val = comp->readValue(item)) {
                    components[std::string{EnchantmentsComponent::Id}] = std::move(*val);
                }
            }
        }

        if (item.mUserData->contains("customColor")
            && !components.mTags.contains(std::string{DyedColorComponent::Id})) {
            if (auto rgb = DyedColorComponent::get(item)) {
                components[std::string{DyedColorComponent::Id}] = CompoundTagVariant{IntTag{static_cast<int>(*rgb)}};
            }
        }
    }

    return components;
}

CompoundTagVariant detail::encodeTextInput(std::string_view textOrJson) {
    if (auto converted = nbt::tryParseJson(textOrJson)) {
        return std::move(*converted);
    }

    return CompoundTagVariant{StringTag{std::string{textOrJson}}};
}

ll::Expected<CompoundTagVariant> detail::encodeRarity(Rarity rarity) {
    auto const rarityName = RarityComponent::name(rarity);
    if (rarityName.empty()) {
        return ll::makeStringError("Invalid Rarity enum value");
    }

    return CompoundTagVariant{StringTag{std::string{rarityName}}};
}

ll::Expected<CompoundTagVariant> detail::encodeLore(std::span<std::string const> lines) {
    CompoundTagVariant list = CompoundTagVariant::array();
    for (auto const& line : lines) {
        list.push_back(encodeTextInput(line));
    }

    return list;
}

ll::Expected<CompoundTagVariant> detail::encodeUseCooldown(UseCooldown const& value) {
    CompoundTag tag;
    tag["seconds"] = FloatTag{value.seconds};
    if (value.cooldownGroup) {
        tag["cooldown_group"] = *value.cooldownGroup;
    }

    return CompoundTagVariant{std::move(tag)};
}

ll::Expected<CompoundTagVariant> detail::encodeTooltipDisplay(TooltipDisplay const& value) {
    CompoundTagVariant hidden = CompoundTagVariant::array();
    for (auto const& id : value.hiddenComponents) {
        hidden.push_back(StringTag{id});
    }

    CompoundTag tag;
    tag["hide_tooltip"]      = ByteTag{value.hideTooltip ? 1 : 0};
    tag["hidden_components"] = std::move(hidden);
    return CompoundTagVariant{std::move(tag)};
}

ll::Expected<CompoundTagVariant> detail::encodeEquippable(Equippable const& value) {
    auto const slotName = EquippableComponent::slotName(value.slot);
    if (slotName.empty()) {
        return ll::makeStringError("Invalid EquipmentSlot value");
    }

    CompoundTag tag;
    tag["slot"]              = std::string{slotName};
    tag["dispensable"]       = ByteTag{value.dispensable ? 1 : 0};
    tag["swappable"]         = ByteTag{value.swappable ? 1 : 0};
    tag["damage_on_hurt"]    = ByteTag{value.damageOnHurt ? 1 : 0};
    tag["equip_on_interact"] = ByteTag{value.equipOnInteract ? 1 : 0};
    tag["can_be_sheared"]    = ByteTag{value.canBeSheared ? 1 : 0};

    if (!value.equipSound.empty() && !value.equipSound.toString().empty()) {
        tag["equip_sound"] = SoundEventNbt::write(value.equipSound);
    }

    if (!value.shearingSound.empty() && !value.shearingSound.toString().empty()) {
        tag["shearing_sound"] = SoundEventNbt::write(value.shearingSound);
    }

    if (value.allowedEntities) {
        CompoundTagVariant allowed = CompoundTagVariant::array();
        for (auto const& entity : *value.allowedEntities) {
            allowed.push_back(StringTag{entity});
        }

        tag["allowed_entities"] = std::move(allowed);
    }

    return CompoundTagVariant{std::move(tag)};
}

ll::Expected<CompoundTagVariant> detail::encodeProfile(Profile const& value) {
    return CompoundTagVariant{ProfileComponent::encode(value)};
}

ll::Expected<CompoundTagVariant> detail::encodeEnchantments(Enchantments const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeFireworkExplosion(FireworkExplosion const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeFireworks(Fireworks const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeContainer(ContainerContents const& value) {
    CompoundTagVariant entries = CompoundTagVariant::array();
    for (auto const& [slot, item] : value.mItems) {
        if (item.isNull() || item.mCount == 0) {
            continue;
        }

        CompoundTag itemTag;
        itemTag["id"]    = item.getTypeName();
        itemTag["count"] = IntTag{static_cast<int>(item.mCount)};

        int const aux = static_cast<int>(item.getAuxValue());
        if (aux != 0) {
            itemTag["data"] = IntTag{aux};
        }

        auto components = collectContainerItemComponents(item);
        if (!components.empty()) {
            itemTag["components"] = std::move(components);
        }

        CompoundTag entry;
        entry["slot"] = IntTag{static_cast<int>(slot)};
        entry["item"] = std::move(itemTag);
        entries.push_back(std::move(entry));
    }

    return entries;
}

ll::Expected<CompoundTagVariant> detail::encodeContainerLoot(ContainerLoot const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeEntityData(EntityData const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeLodestoneTracker(LodestoneTracker const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeCompostable(Compostable const& value) {
    auto encoded = value.toNbt();
    if (!encoded.is_object()) {
        return ll::makeStringError("Invalid Compostable::Provider value");
    }

    return encoded;
}

ll::Expected<CompoundTagVariant> detail::encodeCookingFuel(CookingFuel const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeConsumable(Consumable const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeFood(Food const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeEnchantable(Enchantable const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeDye(ItemColor color) {
    auto name = DyeComponent::name(color);
    if (!name) {
        return ll::makeStringError("Invalid ItemColor value");
    }

    return CompoundTagVariant{StringTag{std::string{*name}}};
}

ll::Expected<CompoundTagVariant> detail::encodeInstrument(Instrument const& value) { return value.toNbt(); }

ll::Expected<CompoundTagVariant> detail::encodeJukeboxPlayable(JukeboxSong const& value) {
    return CompoundTagVariant{StringTag{value.mId}};
}

ll::Expected<CompoundTagVariant> detail::encodeInteractAnimation(InteractAnimation const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeDamageResistant(DamageResistance const& value) {
    auto encoded = value.toNbt();
    if (!encoded.is_object()) {
        if (value.mGroup == DamageResistance::Group::Cause) {
            return ll::makeStringError("Invalid ActorDamageCause value for damage_resistant");
        }

        return ll::makeStringError("Invalid DamageResistance::Group value");
    }

    return encoded;
}

ll::Expected<CompoundTagVariant> detail::encodeDamageType(SharedTypes::Legacy::ActorDamageCause cause) {
    auto const causeName = DamageCauseId::name(cause);
    if (causeName.empty()) {
        return ll::makeStringError("Invalid ActorDamageCause value");
    }

    return CompoundTagVariant{StringTag{"minecraft:" + std::string{causeName}}};
}

ll::Expected<CompoundTagVariant> detail::encodeDeathProtection(DeathProtection const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeKineticWeapon(KineticWeapon const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeCustomModelData(CustomModelData const& value) {
    return CompoundTagVariant{value.toNbt()};
}

ll::Expected<CompoundTagVariant> detail::encodeLock(ItemPredicate const& value) {
    return CompoundTagVariant{value.toNbt()};
}

// 1. rarity
std::optional<Rarity> getRarity(ItemStackBase const& stack) { return RarityComponent::get(stack); }
ll::Expected<void>    setRarity(ItemStackBase& stack, Rarity rarity) {
    return setEncodedComponent(stack, RarityComponent::Id, detail::encodeRarity(rarity));
}

// 2. enchantment_glint_override
std::optional<bool> getEnchantmentGlintOverride(ItemStackBase const& stack) {
    return EnchantmentGlintOverrideComponent::get(stack);
}
ll::Expected<void> setEnchantmentGlintOverride(ItemStackBase& stack, bool enabled) {
    return setComponentNbt(stack, EnchantmentGlintOverrideComponent::Id, CompoundTagVariant{ByteTag{enabled ? 1 : 0}});
}

// 3. custom_name
std::optional<std::string> getCustomName(ItemStackBase const& stack) { return CustomNameComponent::get(stack); }
ll::Expected<void>         setCustomName(ItemStackBase& stack, std::string_view textOrJson) {
    return setComponentNbt(stack, CustomNameComponent::Id, detail::encodeTextInput(textOrJson));
}
ll::Expected<void> setCustomName(ItemStackBase& stack, CompoundTagVariant const& raw) {
    return setComponentNbt(stack, CustomNameComponent::Id, raw);
}

// 4. item_name
std::optional<std::string> getItemName(ItemStackBase const& stack) { return ItemNameBehavior::getName(stack); }
ll::Expected<void>         setItemName(ItemStackBase& stack, std::string_view textOrJson) {
    return setComponentNbt(stack, ItemNameComponent::Id, detail::encodeTextInput(textOrJson));
}
ll::Expected<void> setItemName(ItemStackBase& stack, CompoundTagVariant const& raw) {
    return setComponentNbt(stack, ItemNameComponent::Id, raw);
}

// 5. lore
std::vector<std::string> getLore(ItemStackBase const& stack) { return stack.getCustomLore(); }
ll::Expected<void>       setLore(ItemStackBase& stack, std::span<std::string const> lines) {
    return setEncodedComponent(stack, LoreComponent::Id, detail::encodeLore(lines));
}

// 6. max_stack_size
std::optional<int> getMaxStackSize(ItemStackBase const& stack) { return MaxStackSizeComponent::get(stack); }
ll::Expected<void> setMaxStackSize(ItemStackBase& stack, int maxStackSize) {
    return setComponentNbt(stack, MaxStackSizeComponent::Id, CompoundTagVariant{IntTag{maxStackSize}});
}

// 7. max_damage
std::optional<int> getMaxDamage(ItemStackBase const& stack) { return MaxDamageComponent::get(stack); }
ll::Expected<void> setMaxDamage(ItemStackBase& stack, int maxDamage) {
    return setComponentNbt(stack, MaxDamageComponent::Id, CompoundTagVariant{IntTag{maxDamage}});
}

// 8. damage
std::optional<int> getDamage(ItemStackBase const& stack) { return DamageComponent::get(stack); }
ll::Expected<void> setDamage(ItemStackBase& stack, int damage) {
    return setComponentNbt(stack, DamageComponent::Id, CompoundTagVariant{IntTag{damage}});
}

// 9. unbreakable
bool               isUnbreakable(ItemStackBase const& stack) { return UnbreakableComponent::has(stack); }
ll::Expected<void> setUnbreakable(ItemStackBase& stack, bool enabled) {
    if (enabled) {
        return setComponentNbt(stack, UnbreakableComponent::Id, CompoundTagVariant::object());
    }

    return dropBoolResult(removeComponent(stack, UnbreakableComponent::Id));
}

// 10. repair_cost
std::optional<int> getRepairCost(ItemStackBase const& stack) {
    if (auto const value = RepairCostComponent{}.readValue(stack)) {
        if (auto const cost = nbt::asInteger(*value)) {
            return static_cast<int>(*cost);
        }
    }

    return std::nullopt;
}
ll::Expected<void> setRepairCost(ItemStackBase& stack, int repairCost) {
    return setComponentNbt(stack, RepairCostComponent::Id, CompoundTagVariant{IntTag{repairCost}});
}

// 11. use_cooldown
std::optional<UseCooldown> getUseCooldown(ItemStackBase const& stack) { return UseCooldownComponent::get(stack); }
ll::Expected<void>         setUseCooldown(ItemStackBase& stack, UseCooldown const& value) {
    return setEncodedComponent(stack, UseCooldownComponent::Id, detail::encodeUseCooldown(value));
}

// 12. tooltip_display
std::optional<TooltipDisplay> getTooltipDisplay(ItemStackBase const& stack) {
    return TooltipDisplayComponent::get(stack);
}
ll::Expected<void> setTooltipDisplay(ItemStackBase& stack, TooltipDisplay const& value) {
    return setEncodedComponent(stack, TooltipDisplayComponent::Id, detail::encodeTooltipDisplay(value));
}

// 13. glider
bool               hasGlider(ItemStackBase const& stack) { return GliderComponent::has(stack); }
ll::Expected<void> setGlider(ItemStackBase& stack, bool enabled) {
    if (enabled) {
        return setComponentNbt(stack, GliderComponent::Id, CompoundTagVariant::object());
    }

    return dropBoolResult(removeComponent(stack, GliderComponent::Id));
}

// 14. equippable
std::optional<Equippable> getEquippable(ItemStackBase const& stack) { return EquippableComponent::get(stack); }
ll::Expected<void>        setEquippable(ItemStackBase& stack, Equippable const& value) {
    return setEncodedComponent(stack, EquippableComponent::Id, detail::encodeEquippable(value));
}

// 15. profile
std::optional<Profile> getProfile(ItemStackBase const& stack) { return ProfileComponent::get(stack); }
ll::Expected<void>     setProfile(ItemStackBase& stack, Profile const& value) {
    return setEncodedComponent(stack, ProfileComponent::Id, detail::encodeProfile(value));
}

// 16. custom_data
std::optional<CompoundTag> getCustomData(ItemStackBase const& stack) { return CustomDataComponent::get(stack); }
ll::Expected<void>         setCustomData(ItemStackBase& stack, CompoundTag const& value) {
    return setComponentNbt(stack, CustomDataComponent::Id, CompoundTagVariant{value});
}

// 17. dyed_color
std::optional<std::uint32_t> getDyedColor(ItemStackBase const& stack) { return DyedColorComponent::get(stack); }
ll::Expected<void>           setDyedColor(ItemStackBase& stack, std::uint32_t rgb) {
    return setComponentNbt(
        stack,
        DyedColorComponent::Id,
        CompoundTagVariant{IntTag{static_cast<int>(rgb & 0xFFFFFFu)}}
    );
}

// 18. enchantments
std::optional<Enchantments> getEnchantments(ItemStackBase const& stack) { return EnchantmentsComponent::get(stack); }
ll::Expected<void>          setEnchantments(ItemStackBase& stack, Enchantments const& value) {
    return setEncodedComponent(stack, EnchantmentsComponent::Id, detail::encodeEnchantments(value));
}

// 19. firework_explosion
std::optional<FireworkExplosion> getFireworkExplosion(ItemStackBase const& stack) {
    return FireworkExplosionComponent::get(stack);
}
ll::Expected<void> setFireworkExplosion(ItemStackBase& stack, FireworkExplosion const& value) {
    return setEncodedComponent(stack, FireworkExplosionComponent::Id, detail::encodeFireworkExplosion(value));
}

// 20. fireworks
std::optional<Fireworks> getFireworks(ItemStackBase const& stack) { return FireworksComponent::get(stack); }
ll::Expected<void>       setFireworks(ItemStackBase& stack, Fireworks const& value) {
    return setEncodedComponent(stack, FireworksComponent::Id, detail::encodeFireworks(value));
}

// 21. container
std::optional<ContainerContents> getContainer(ItemStackBase const& stack) { return ContainerComponent::get(stack); }
ll::Expected<void>               setContainer(ItemStackBase& stack, ContainerContents const& value) {
    return setEncodedComponent(stack, ContainerComponent::Id, detail::encodeContainer(value));
}

// 22. container_loot
std::optional<ContainerLoot> getContainerLoot(ItemStackBase const& stack) { return ContainerLootComponent::get(stack); }
ll::Expected<void>           setContainerLoot(ItemStackBase& stack, ContainerLoot const& value) {
    return setEncodedComponent(stack, ContainerLootComponent::Id, detail::encodeContainerLoot(value));
}

// 23. entity_data
std::optional<EntityData> getEntityData(ItemStackBase const& stack) { return EntityDataComponent::get(stack); }
ll::Expected<void>        setEntityData(ItemStackBase& stack, EntityData const& value) {
    return setEncodedComponent(stack, EntityDataComponent::Id, detail::encodeEntityData(value));
}

// 24. lodestone_tracker
std::optional<LodestoneTracker> getLodestoneTracker(ItemStackBase const& stack) {
    return LodestoneTrackerComponent::get(stack);
}
ll::Expected<void> setLodestoneTracker(ItemStackBase& stack, LodestoneTracker const& value) {
    return setEncodedComponent(stack, LodestoneTrackerComponent::Id, detail::encodeLodestoneTracker(value));
}

// 25. compostable
std::optional<Compostable> getCompostable(ItemStackBase const& stack) { return CompostableComponent::get(stack); }
ll::Expected<void>         setCompostable(ItemStackBase& stack, Compostable const& value) {
    return setEncodedComponent(stack, CompostableComponent::Id, detail::encodeCompostable(value));
}

// 26. cooking_fuel
std::optional<CookingFuel> getCookingFuel(ItemStackBase const& stack) { return CookingFuelComponent::get(stack); }
ll::Expected<void>         setCookingFuel(ItemStackBase& stack, CookingFuel const& value) {
    return setEncodedComponent(stack, CookingFuelComponent::Id, detail::encodeCookingFuel(value));
}

// 27. consumable
std::optional<Consumable> getConsumable(ItemStackBase const& stack) { return ConsumableComponent::get(stack); }
ll::Expected<void>        setConsumable(ItemStackBase& stack, Consumable const& value) {
    return setEncodedComponent(stack, ConsumableComponent::Id, detail::encodeConsumable(value));
}

// 28. food
std::optional<Food> getFood(ItemStackBase const& stack) { return FoodComponent::get(stack); }
ll::Expected<void>  setFood(ItemStackBase& stack, Food const& value) {
    return setEncodedComponent(stack, FoodComponent::Id, detail::encodeFood(value));
}

// 29. enchantable
std::optional<Enchantable> getEnchantable(ItemStackBase const& stack) { return EnchantableComponent::get(stack); }
ll::Expected<void>         setEnchantable(ItemStackBase& stack, Enchantable const& value) {
    return setEncodedComponent(stack, EnchantableComponent::Id, detail::encodeEnchantable(value));
}

// 30. dye
std::optional<ItemColor> getDye(ItemStackBase const& stack) { return DyeComponent::get(stack); }
ll::Expected<void>       setDye(ItemStackBase& stack, ItemColor color) {
    return setEncodedComponent(stack, DyeComponent::Id, detail::encodeDye(color));
}

// 31. instrument
std::optional<Instrument> getInstrument(ItemStackBase const& stack) { return InstrumentComponent::get(stack); }
ll::Expected<void>        setInstrument(ItemStackBase& stack, Instrument const& value) {
    return setEncodedComponent(stack, InstrumentComponent::Id, detail::encodeInstrument(value));
}

// 32. jukebox_playable
std::optional<JukeboxSong> getJukeboxPlayable(ItemStackBase const& stack) {
    return JukeboxPlayableComponent::get(stack);
}
ll::Expected<void> setJukeboxPlayable(ItemStackBase& stack, JukeboxSong const& value) {
    return setEncodedComponent(stack, JukeboxPlayableComponent::Id, detail::encodeJukeboxPlayable(value));
}

// 33. interact_animation
std::optional<InteractAnimation> getInteractAnimation(ItemStackBase const& stack) {
    return InteractAnimationComponent::get(stack);
}
ll::Expected<void> setInteractAnimation(ItemStackBase& stack, InteractAnimation const& value) {
    return setEncodedComponent(stack, InteractAnimationComponent::Id, detail::encodeInteractAnimation(value));
}

// 34. damage_resistant
std::optional<DamageResistance> getDamageResistant(ItemStackBase const& stack) {
    return DamageResistantComponent::get(stack);
}
ll::Expected<void> setDamageResistant(ItemStackBase& stack, DamageResistance const& value) {
    return setEncodedComponent(stack, DamageResistantComponent::Id, detail::encodeDamageResistant(value));
}

// 35. damage_type
std::optional<SharedTypes::Legacy::ActorDamageCause> getDamageType(ItemStackBase const& stack) {
    return DamageTypeComponent::get(stack);
}
ll::Expected<void> setDamageType(ItemStackBase& stack, SharedTypes::Legacy::ActorDamageCause cause) {
    return setEncodedComponent(stack, DamageTypeComponent::Id, detail::encodeDamageType(cause));
}

// 36. death_protection
std::optional<DeathProtection> getDeathProtection(ItemStackBase const& stack) {
    return DeathProtectionComponent::get(stack);
}
ll::Expected<void> setDeathProtection(ItemStackBase& stack, DeathProtection const& value) {
    return setEncodedComponent(stack, DeathProtectionComponent::Id, detail::encodeDeathProtection(value));
}

// 37. kinetic_weapon
std::optional<KineticWeapon> getKineticWeapon(ItemStackBase const& stack) { return KineticWeaponComponent::get(stack); }
ll::Expected<void>           setKineticWeapon(ItemStackBase& stack, KineticWeapon const& value) {
    return setEncodedComponent(stack, KineticWeaponComponent::Id, detail::encodeKineticWeapon(value));
}

// 38. custom_model_data
std::optional<CustomModelData> getCustomModelData(ItemStackBase const& stack) {
    return CustomModelDataComponent::get(stack);
}
ll::Expected<void> setCustomModelData(ItemStackBase& stack, CustomModelData const& value) {
    return setEncodedComponent(stack, CustomModelDataComponent::Id, detail::encodeCustomModelData(value));
}

// 39. item_model
std::optional<std::string> getItemModel(ItemStackBase const& stack) { return ItemModelComponent::get(stack); }
ll::Expected<void>         setItemModel(ItemStackBase& stack, std::string_view modelId) {
    return setComponentNbt(stack, ItemModelComponent::Id, CompoundTagVariant{StringTag{std::string{modelId}}});
}
std::string getEffectiveItemModel(ItemStackBase const& stack) { return ItemModelComponent::effectiveId(stack); }

// 40. lock
std::optional<ItemPredicate> getLock(ItemStackBase const& stack) { return LockComponent::get(stack); }
ll::Expected<void>           setLock(ItemStackBase& stack, ItemPredicate const& value) {
    return setEncodedComponent(stack, LockComponent::Id, detail::encodeLock(value));
}

// Fluent builder typed methods.
ItemComponentBuilder& ItemComponentBuilder::rarity(Rarity value) {
    setEncoded(RarityComponent::Id, detail::encodeRarity(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::enchantmentGlintOverride(bool enabled) {
    return setNbt(EnchantmentGlintOverrideComponent::Id, CompoundTagVariant{ByteTag{enabled ? 1 : 0}});
}

ItemComponentBuilder& ItemComponentBuilder::customName(std::string_view textOrJson) {
    return setNbt(CustomNameComponent::Id, detail::encodeTextInput(textOrJson));
}

ItemComponentBuilder& ItemComponentBuilder::customName(CompoundTagVariant const& raw) {
    return setNbt(CustomNameComponent::Id, raw);
}

ItemComponentBuilder& ItemComponentBuilder::itemName(std::string_view textOrJson) {
    return setNbt(ItemNameComponent::Id, detail::encodeTextInput(textOrJson));
}

ItemComponentBuilder& ItemComponentBuilder::itemName(CompoundTagVariant const& raw) {
    return setNbt(ItemNameComponent::Id, raw);
}

ItemComponentBuilder& ItemComponentBuilder::lore(std::span<std::string const> lines) {
    setEncoded(LoreComponent::Id, detail::encodeLore(lines));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::maxStackSize(int value) {
    return setNbt(MaxStackSizeComponent::Id, CompoundTagVariant{IntTag{value}});
}

ItemComponentBuilder& ItemComponentBuilder::maxDamage(int value) {
    return setNbt(MaxDamageComponent::Id, CompoundTagVariant{IntTag{value}});
}

ItemComponentBuilder& ItemComponentBuilder::damage(int value) {
    return setNbt(DamageComponent::Id, CompoundTagVariant{IntTag{value}});
}

ItemComponentBuilder& ItemComponentBuilder::unbreakable(bool enabled) {
    if (enabled) {
        return setNbt(UnbreakableComponent::Id, CompoundTagVariant::object());
    }

    return remove(UnbreakableComponent::Id);
}

ItemComponentBuilder& ItemComponentBuilder::repairCost(int value) {
    return setNbt(RepairCostComponent::Id, CompoundTagVariant{IntTag{value}});
}

ItemComponentBuilder& ItemComponentBuilder::useCooldown(UseCooldown const& value) {
    setEncoded(UseCooldownComponent::Id, detail::encodeUseCooldown(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::tooltipDisplay(TooltipDisplay const& value) {
    setEncoded(TooltipDisplayComponent::Id, detail::encodeTooltipDisplay(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::glider(bool enabled) {
    if (enabled) {
        return setNbt(GliderComponent::Id, CompoundTagVariant::object());
    }

    return remove(GliderComponent::Id);
}

ItemComponentBuilder& ItemComponentBuilder::equippable(Equippable const& value) {
    setEncoded(EquippableComponent::Id, detail::encodeEquippable(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::profile(Profile const& value) {
    setEncoded(ProfileComponent::Id, detail::encodeProfile(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::customData(CompoundTag const& value) {
    return setNbt(CustomDataComponent::Id, CompoundTagVariant{value});
}

ItemComponentBuilder& ItemComponentBuilder::dyedColor(std::uint32_t rgb) {
    return setNbt(DyedColorComponent::Id, CompoundTagVariant{IntTag{static_cast<int>(rgb & 0xFFFFFFu)}});
}

ItemComponentBuilder& ItemComponentBuilder::enchantments(Enchantments const& value) {
    setEncoded(EnchantmentsComponent::Id, detail::encodeEnchantments(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::fireworkExplosion(FireworkExplosion const& value) {
    setEncoded(FireworkExplosionComponent::Id, detail::encodeFireworkExplosion(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::fireworks(Fireworks const& value) {
    setEncoded(FireworksComponent::Id, detail::encodeFireworks(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::container(ContainerContents const& value) {
    setEncoded(ContainerComponent::Id, detail::encodeContainer(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::containerLoot(ContainerLoot const& value) {
    setEncoded(ContainerLootComponent::Id, detail::encodeContainerLoot(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::entityData(EntityData const& value) {
    setEncoded(EntityDataComponent::Id, detail::encodeEntityData(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::lodestoneTracker(LodestoneTracker const& value) {
    setEncoded(LodestoneTrackerComponent::Id, detail::encodeLodestoneTracker(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::compostable(Compostable const& value) {
    setEncoded(CompostableComponent::Id, detail::encodeCompostable(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::cookingFuel(CookingFuel const& value) {
    setEncoded(CookingFuelComponent::Id, detail::encodeCookingFuel(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::consumable(Consumable const& value) {
    setEncoded(ConsumableComponent::Id, detail::encodeConsumable(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::food(Food const& value) {
    setEncoded(FoodComponent::Id, detail::encodeFood(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::enchantable(Enchantable const& value) {
    setEncoded(EnchantableComponent::Id, detail::encodeEnchantable(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::dye(ItemColor color) {
    setEncoded(DyeComponent::Id, detail::encodeDye(color));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::instrument(Instrument const& value) {
    setEncoded(InstrumentComponent::Id, detail::encodeInstrument(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::jukeboxPlayable(JukeboxSong const& value) {
    setEncoded(JukeboxPlayableComponent::Id, detail::encodeJukeboxPlayable(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::interactAnimation(InteractAnimation const& value) {
    setEncoded(InteractAnimationComponent::Id, detail::encodeInteractAnimation(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::damageResistant(DamageResistance const& value) {
    setEncoded(DamageResistantComponent::Id, detail::encodeDamageResistant(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::damageType(SharedTypes::Legacy::ActorDamageCause cause) {
    setEncoded(DamageTypeComponent::Id, detail::encodeDamageType(cause));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::deathProtection(DeathProtection const& value) {
    setEncoded(DeathProtectionComponent::Id, detail::encodeDeathProtection(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::kineticWeapon(KineticWeapon const& value) {
    setEncoded(KineticWeaponComponent::Id, detail::encodeKineticWeapon(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::customModelData(CustomModelData const& value) {
    setEncoded(CustomModelDataComponent::Id, detail::encodeCustomModelData(value));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::itemModel(std::string_view modelId) {
    return setNbt(ItemModelComponent::Id, CompoundTagVariant{StringTag{std::string{modelId}}});
}

ItemComponentBuilder& ItemComponentBuilder::lock(ItemPredicate const& value) {
    setEncoded(LockComponent::Id, detail::encodeLock(value));
    return *this;
}

} // namespace companion::api
