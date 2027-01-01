#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>

#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/deps/shared_types/legacy/actor/ActorDamageCause.h>
#include <mc/world/item/ItemColor.h>
#include <mc/world/item/ItemStack.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class ItemStackBase;
class Player;

namespace companion {

enum class Rarity;
struct Compostable;
struct Consumable;
struct ContainerContents;
struct ContainerLoot;
struct CookingFuel;
struct CustomModelData;
struct DamageResistance;
struct DeathProtection;
struct Enchantable;
struct Enchantments;
struct EntityData;
struct Equippable;
struct FireworkExplosion;
struct Fireworks;
struct Food;
struct Instrument;
struct InteractAnimation;
struct ItemPredicate;
struct JukeboxSong;
struct KineticWeapon;
struct LodestoneTracker;
struct Profile;
struct TooltipDisplay;
struct UseCooldown;

} // namespace companion

namespace companion::api {

// Registry & inspection.
MYCOMPANION_NDAPI bool isRegistered(std::string_view id);

MYCOMPANION_NDAPI std::vector<std::string> listRegisteredIds();

MYCOMPANION_NDAPI std::optional<std::string> normalizeComponentId(std::string_view id);

MYCOMPANION_NDAPI bool hasComponent(ItemStackBase const& stack, std::string_view id);

MYCOMPANION_NDAPI std::optional<CompoundTagVariant> getComponentNbt(ItemStackBase const& stack, std::string_view id);

MYCOMPANION_NDAPI CompoundTag getAllComponentsNbt(ItemStackBase const& stack);

MYCOMPANION_NDAPI std::optional<std::string> getComponentSnbt(ItemStackBase const& stack, std::string_view id);

MYCOMPANION_NDAPI std::string getAllComponentsSnbt(ItemStackBase const& stack);

MYCOMPANION_NDAPI ll::Expected<bool>
matchesComponent(ItemStackBase const& stack, std::string_view id, CompoundTagVariant const& expected);

MYCOMPANION_NDAPI bool matchesPredicate(ItemStackBase const& stack, ItemPredicate const& predicate);

// Universal validated mutations (fires ComponentApplying/Applied and ComponentRemoving/Removed events).
MYCOMPANION_NDAPI ll::Expected<void>
setComponentNbt(ItemStackBase& stack, std::string_view id, CompoundTagVariant const& raw);

MYCOMPANION_NDAPI ll::Expected<void>
setComponentSnbt(ItemStackBase& stack, std::string_view id, std::string_view snbtValue);

MYCOMPANION_NDAPI ll::Expected<void>
setComponentJson(ItemStackBase& stack, std::string_view id, Json::Value const& jsonValue);

MYCOMPANION_NDAPI ll::Expected<bool> removeComponent(ItemStackBase& stack, std::string_view id);

MYCOMPANION_API std::size_t clearAllComponents(ItemStackBase& stack);

// Atomic batch patches & item creation/giving.
MYCOMPANION_NDAPI ll::Expected<void> applyPatchNbt(ItemStackBase& stack, CompoundTag const& patch);

// Supports both compound SNBT ({rarity:"epic",glider:{}}) and command bracket syntax ([rarity=epic,glider={},!damage]).
MYCOMPANION_NDAPI ll::Expected<void> applyPatchSnbt(ItemStackBase& stack, std::string_view snbt);

MYCOMPANION_NDAPI ll::Expected<void> applyPatchJson(ItemStackBase& stack, Json::Value const& patch);

MYCOMPANION_NDAPI ll::Expected<ItemStack>
createItemStack(std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {});

MYCOMPANION_NDAPI ll::Expected<ItemStack>
giveItem(Player& player, std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {});

// Typed accessors for all 40 built-in components.
MYCOMPANION_NDAPI std::optional<Rarity> getRarity(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setRarity(ItemStackBase& stack, Rarity rarity);

MYCOMPANION_NDAPI std::optional<bool> getEnchantmentGlintOverride(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setEnchantmentGlintOverride(ItemStackBase& stack, bool enabled);

MYCOMPANION_NDAPI std::optional<std::string> getCustomName(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setCustomName(ItemStackBase& stack, std::string_view textOrJson);
MYCOMPANION_NDAPI ll::Expected<void> setCustomName(ItemStackBase& stack, CompoundTagVariant const& raw);

MYCOMPANION_NDAPI std::optional<std::string> getItemName(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setItemName(ItemStackBase& stack, std::string_view textOrJson);
MYCOMPANION_NDAPI ll::Expected<void> setItemName(ItemStackBase& stack, CompoundTagVariant const& raw);

MYCOMPANION_NDAPI std::vector<std::string> getLore(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setLore(ItemStackBase& stack, std::span<std::string const> lines);

MYCOMPANION_NDAPI std::optional<int> getMaxStackSize(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setMaxStackSize(ItemStackBase& stack, int maxStackSize);

MYCOMPANION_NDAPI std::optional<int> getMaxDamage(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setMaxDamage(ItemStackBase& stack, int maxDamage);

MYCOMPANION_NDAPI std::optional<int> getDamage(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setDamage(ItemStackBase& stack, int damage);

MYCOMPANION_NDAPI bool isUnbreakable(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setUnbreakable(ItemStackBase& stack, bool enabled);

MYCOMPANION_NDAPI std::optional<int> getRepairCost(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setRepairCost(ItemStackBase& stack, int repairCost);

MYCOMPANION_NDAPI std::optional<UseCooldown> getUseCooldown(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setUseCooldown(ItemStackBase& stack, UseCooldown const& value);

MYCOMPANION_NDAPI std::optional<TooltipDisplay> getTooltipDisplay(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setTooltipDisplay(ItemStackBase& stack, TooltipDisplay const& value);

MYCOMPANION_NDAPI bool hasGlider(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setGlider(ItemStackBase& stack, bool enabled);

MYCOMPANION_NDAPI std::optional<Equippable> getEquippable(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setEquippable(ItemStackBase& stack, Equippable const& value);

MYCOMPANION_NDAPI std::optional<Profile> getProfile(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setProfile(ItemStackBase& stack, Profile const& value);

MYCOMPANION_NDAPI std::optional<CompoundTag> getCustomData(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setCustomData(ItemStackBase& stack, CompoundTag const& value);

MYCOMPANION_NDAPI std::optional<std::uint32_t> getDyedColor(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setDyedColor(ItemStackBase& stack, std::uint32_t rgb);

MYCOMPANION_NDAPI std::optional<Enchantments> getEnchantments(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setEnchantments(ItemStackBase& stack, Enchantments const& value);

MYCOMPANION_NDAPI std::optional<FireworkExplosion> getFireworkExplosion(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setFireworkExplosion(ItemStackBase& stack, FireworkExplosion const& value);

MYCOMPANION_NDAPI std::optional<Fireworks> getFireworks(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setFireworks(ItemStackBase& stack, Fireworks const& value);

MYCOMPANION_NDAPI std::optional<ContainerContents> getContainer(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setContainer(ItemStackBase& stack, ContainerContents const& value);

MYCOMPANION_NDAPI std::optional<ContainerLoot> getContainerLoot(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setContainerLoot(ItemStackBase& stack, ContainerLoot const& value);

MYCOMPANION_NDAPI std::optional<EntityData> getEntityData(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setEntityData(ItemStackBase& stack, EntityData const& value);

MYCOMPANION_NDAPI std::optional<LodestoneTracker> getLodestoneTracker(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setLodestoneTracker(ItemStackBase& stack, LodestoneTracker const& value);

MYCOMPANION_NDAPI std::optional<Compostable> getCompostable(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setCompostable(ItemStackBase& stack, Compostable const& value);

MYCOMPANION_NDAPI std::optional<CookingFuel> getCookingFuel(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setCookingFuel(ItemStackBase& stack, CookingFuel const& value);

MYCOMPANION_NDAPI std::optional<Consumable> getConsumable(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setConsumable(ItemStackBase& stack, Consumable const& value);

MYCOMPANION_NDAPI std::optional<Food> getFood(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setFood(ItemStackBase& stack, Food const& value);

MYCOMPANION_NDAPI std::optional<Enchantable> getEnchantable(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setEnchantable(ItemStackBase& stack, Enchantable const& value);

MYCOMPANION_NDAPI std::optional<ItemColor> getDye(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setDye(ItemStackBase& stack, ItemColor color);

MYCOMPANION_NDAPI std::optional<Instrument> getInstrument(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setInstrument(ItemStackBase& stack, Instrument const& value);

MYCOMPANION_NDAPI std::optional<JukeboxSong> getJukeboxPlayable(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setJukeboxPlayable(ItemStackBase& stack, JukeboxSong const& value);

MYCOMPANION_NDAPI std::optional<InteractAnimation> getInteractAnimation(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setInteractAnimation(ItemStackBase& stack, InteractAnimation const& value);

MYCOMPANION_NDAPI std::optional<DamageResistance> getDamageResistant(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setDamageResistant(ItemStackBase& stack, DamageResistance const& value);

MYCOMPANION_NDAPI std::optional<SharedTypes::Legacy::ActorDamageCause> getDamageType(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setDamageType(ItemStackBase& stack, SharedTypes::Legacy::ActorDamageCause cause);

MYCOMPANION_NDAPI std::optional<DeathProtection> getDeathProtection(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setDeathProtection(ItemStackBase& stack, DeathProtection const& value);

MYCOMPANION_NDAPI std::optional<KineticWeapon> getKineticWeapon(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setKineticWeapon(ItemStackBase& stack, KineticWeapon const& value);

MYCOMPANION_NDAPI std::optional<CustomModelData> getCustomModelData(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setCustomModelData(ItemStackBase& stack, CustomModelData const& value);

MYCOMPANION_NDAPI std::optional<std::string> getItemModel(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setItemModel(ItemStackBase& stack, std::string_view modelId);
MYCOMPANION_NDAPI std::string getEffectiveItemModel(ItemStackBase const& stack);

MYCOMPANION_NDAPI std::optional<ItemPredicate> getLock(ItemStackBase const& stack);
MYCOMPANION_NDAPI ll::Expected<void> setLock(ItemStackBase& stack, ItemPredicate const& value);

class ItemComponentBuilder final {
public:
    MYCOMPANION_API explicit ItemComponentBuilder(ItemStackBase& stack);

    MYCOMPANION_API ItemComponentBuilder& setNbt(std::string_view id, CompoundTagVariant const& raw);
    MYCOMPANION_API ItemComponentBuilder& setSnbt(std::string_view id, std::string_view snbtValue);
    MYCOMPANION_API ItemComponentBuilder& setJson(std::string_view id, Json::Value const& jsonValue);
    MYCOMPANION_API ItemComponentBuilder& remove(std::string_view id);

    MYCOMPANION_API ItemComponentBuilder& rarity(Rarity value);
    MYCOMPANION_API ItemComponentBuilder& enchantmentGlintOverride(bool enabled);
    MYCOMPANION_API ItemComponentBuilder& customName(std::string_view textOrJson);
    MYCOMPANION_API ItemComponentBuilder& customName(CompoundTagVariant const& raw);
    MYCOMPANION_API ItemComponentBuilder& itemName(std::string_view textOrJson);
    MYCOMPANION_API ItemComponentBuilder& itemName(CompoundTagVariant const& raw);
    MYCOMPANION_API ItemComponentBuilder& lore(std::span<std::string const> lines);
    MYCOMPANION_API ItemComponentBuilder& maxStackSize(int value);
    MYCOMPANION_API ItemComponentBuilder& maxDamage(int value);
    MYCOMPANION_API ItemComponentBuilder& damage(int value);
    MYCOMPANION_API ItemComponentBuilder& unbreakable(bool enabled = true);
    MYCOMPANION_API ItemComponentBuilder& repairCost(int value);
    MYCOMPANION_API ItemComponentBuilder& useCooldown(UseCooldown const& value);
    MYCOMPANION_API ItemComponentBuilder& tooltipDisplay(TooltipDisplay const& value);
    MYCOMPANION_API ItemComponentBuilder& glider(bool enabled = true);
    MYCOMPANION_API ItemComponentBuilder& equippable(Equippable const& value);
    MYCOMPANION_API ItemComponentBuilder& profile(Profile const& value);
    MYCOMPANION_API ItemComponentBuilder& customData(CompoundTag const& value);
    MYCOMPANION_API ItemComponentBuilder& dyedColor(std::uint32_t rgb);
    MYCOMPANION_API ItemComponentBuilder& enchantments(Enchantments const& value);
    MYCOMPANION_API ItemComponentBuilder& fireworkExplosion(FireworkExplosion const& value);
    MYCOMPANION_API ItemComponentBuilder& fireworks(Fireworks const& value);
    MYCOMPANION_API ItemComponentBuilder& container(ContainerContents const& value);
    MYCOMPANION_API ItemComponentBuilder& containerLoot(ContainerLoot const& value);
    MYCOMPANION_API ItemComponentBuilder& entityData(EntityData const& value);
    MYCOMPANION_API ItemComponentBuilder& lodestoneTracker(LodestoneTracker const& value);
    MYCOMPANION_API ItemComponentBuilder& compostable(Compostable const& value);
    MYCOMPANION_API ItemComponentBuilder& cookingFuel(CookingFuel const& value);
    MYCOMPANION_API ItemComponentBuilder& consumable(Consumable const& value);
    MYCOMPANION_API ItemComponentBuilder& food(Food const& value);
    MYCOMPANION_API ItemComponentBuilder& enchantable(Enchantable const& value);
    MYCOMPANION_API ItemComponentBuilder& dye(ItemColor color);
    MYCOMPANION_API ItemComponentBuilder& instrument(Instrument const& value);
    MYCOMPANION_API ItemComponentBuilder& jukeboxPlayable(JukeboxSong const& value);
    MYCOMPANION_API ItemComponentBuilder& interactAnimation(InteractAnimation const& value);
    MYCOMPANION_API ItemComponentBuilder& damageResistant(DamageResistance const& value);
    MYCOMPANION_API ItemComponentBuilder& damageType(SharedTypes::Legacy::ActorDamageCause cause);
    MYCOMPANION_API ItemComponentBuilder& deathProtection(DeathProtection const& value);
    MYCOMPANION_API ItemComponentBuilder& kineticWeapon(KineticWeapon const& value);
    MYCOMPANION_API ItemComponentBuilder& customModelData(CustomModelData const& value);
    MYCOMPANION_API ItemComponentBuilder& itemModel(std::string_view modelId);
    MYCOMPANION_API ItemComponentBuilder& lock(ItemPredicate const& value);

    MYCOMPANION_NDAPI ll::Expected<void> apply();

private:
    void setEncoded(std::string_view id, ll::Expected<CompoundTagVariant> encoded);

    ItemStackBase*             mStack;
    CompoundTag                mPatch;
    std::optional<std::string> mError;
};

MYCOMPANION_NDAPI ItemComponentBuilder edit(ItemStackBase& stack);

} // namespace companion::api
