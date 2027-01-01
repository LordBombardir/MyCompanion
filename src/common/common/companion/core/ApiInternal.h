#pragma once

#include <ll/api/Expected.h>

#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/deps/shared_types/legacy/actor/ActorDamageCause.h>
#include <mc/world/item/ItemColor.h>

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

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

namespace companion::api::detail {

[[nodiscard]] CompoundTagVariant encodeTextInput(std::string_view textOrJson);

[[nodiscard]] ll::Expected<CompoundTagVariant> encodeRarity(Rarity rarity);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeLore(std::span<std::string const> lines);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeUseCooldown(UseCooldown const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeTooltipDisplay(TooltipDisplay const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeEquippable(Equippable const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeProfile(Profile const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeEnchantments(Enchantments const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeFireworkExplosion(FireworkExplosion const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeFireworks(Fireworks const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeContainer(ContainerContents const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeContainerLoot(ContainerLoot const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeEntityData(EntityData const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeLodestoneTracker(LodestoneTracker const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeCompostable(Compostable const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeCookingFuel(CookingFuel const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeConsumable(Consumable const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeFood(Food const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeEnchantable(Enchantable const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeDye(ItemColor color);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeInstrument(Instrument const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeJukeboxPlayable(JukeboxSong const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeInteractAnimation(InteractAnimation const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeDamageResistant(DamageResistance const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeDamageType(SharedTypes::Legacy::ActorDamageCause cause);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeDeathProtection(DeathProtection const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeKineticWeapon(KineticWeapon const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeCustomModelData(CustomModelData const& value);
[[nodiscard]] ll::Expected<CompoundTagVariant> encodeLock(ItemPredicate const& value);

} // namespace companion::api::detail
