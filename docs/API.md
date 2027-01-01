[![English](https://custom-icon-badges.demolab.com/badge/-English-gray?style=for-the-badge)](API.md) [![Russian](https://custom-icon-badges.demolab.com/badge/-Russian-green?style=for-the-badge)](API.ru.md)

[Back to README](../README.md) · [Component reference](COMPONENTS.md)

# MyCompanion Developer API

MyCompanion exposes a C++20 API for reading, writing, validating, patching, and extending Java-style item components on Minecraft Bedrock `ItemStackBase` objects.

All public API symbols live in `namespace companion::api` (component value structs and base classes live in `namespace companion`). Staged SDK headers are placed in `bin/include/companion/api/` (or `include/companion/api/` in release archives; source headers live under `src/common/common/companion/api/`), with umbrella header `companion/api/CompanionApi.h`.

## Contents

- [Integration modes](#integration-modes)
  - [Direct C++ DLL API (hard dependency)](#direct-c-dll-api-hard-dependency)
  - [Optional service via ServiceManager (soft dependency)](#optional-service-via-servicemanager-soft-dependency)
- [Header overview](#header-overview)
- [Fluent builder](#fluent-builder)
- [Typed accessors for all 40 built-in components](#typed-accessors-for-all-40-built-in-components)
- [Universal NBT, SNBT, and JSON access](#universal-nbt-snbt-and-json-access)
  - [Registry and inspection](#registry-and-inspection)
  - [Mutations and removal](#mutations-and-removal)
  - [Atomic patches, item creation, and giving](#atomic-patches-item-creation-and-giving)
- [Registering custom components](#registering-custom-components)
  - [Descriptor-based registration with RAII](#descriptor-based-registration-with-raii)
  - [Subclassing ItemComponent and intermediate bases](#subclassing-itemcomponent-and-intermediate-bases)
- [Lifecycle events](#lifecycle-events)
- [Utilities](#utilities)
- [Thread safety and lifecycle notes](#thread-safety-and-lifecycle-notes)

## Integration modes

MyCompanion supports two integration models. Choose the one that matches whether your mod requires MyCompanion at runtime.

| Aspect | Direct C++ DLL API | `CompanionService` (`ServiceManager`) |
|---|---|---|
| Dependency type | Hard (`MyCompanion.lib` linked) | Soft (header-only interface, no `.lib` link) |
| Entry header | `<companion/api/CompanionApi.h>` | `<companion/api/Service.h>` |
| Missing MyCompanion | Mod fails to load | Mod loads cleanly; service lookup returns error/`nullptr` |
| Typed accessors & `edit(stack)` | Yes | No (use NBT / SNBT / JSON methods) |
| Lifecycle events (`EventBus`) | Yes | No |
| RAII `ComponentRegistration` | Yes | Raw `std::uint64_t` token + `unregisterCustomComponent` |
| Give-JSON codecs | Yes | No |
| Custom component registration | Yes | Yes |
| Universal CRUD, patches, `createItemStack`, `giveItem`, utilities | Yes | Yes |

### Direct C++ DLL API (hard dependency)

Use the direct DLL API when MyCompanion is a required dependency of your mod.

1. Declare the dependency in your `lip.toml`:

   ```toml
   [variants."".deps]
   "github.com/LordBombardir/MyCompanion" = ">=26.60.0 <26.61.0"
   ```

2. Add the staged SDK include directory and link against the import library `MyCompanion.lib`:

   | Artifact | Local `xmake` build | Release archive |
   |---|---|---|
   | Headers | `bin/include/` | `include/` |
   | Import library | `bin/lib/MyCompanion.lib` | `lib/MyCompanion.lib` |
   | Runtime DLL | `bin/MyCompanion/MyCompanion.dll` | `MyCompanion/MyCompanion.dll` |

   The `server` and `client` release archives each ship their respective side's `.lib` and `.dll`. Note that `lip` installs only `MyCompanion/` (the runtime mod); the SDK `include/` and `lib/` directories come from the release archive or a local build.
   The build targets **Windows x64**, **LeviLamina 26.60.14**, and **C++20** with `_HAS_CXX23=1`.

3. Include the umbrella header:

   ```cpp
   #include <companion/api/CompanionApi.h>
   ```

4. Do **not** define `MYCOMPANION_EXPORT` in consumer mods. `companion/api/Export.h` switches automatically:

   - `MYCOMPANION_API` expands to `LL_SHARED_EXPORT` while building MyCompanion and `LL_SHARED_IMPORT` in consumers.
   - `MYCOMPANION_NDAPI` expands to `[[nodiscard]] MYCOMPANION_API`.
   - `companion::api::ApiVersion` is currently `1` (`inline constexpr std::uint32_t ApiVersion = 1`).

```cpp
#include <companion/api/CompanionApi.h>

#include <ll/api/mod/NativeMod.h>

static bool checkApiVersion(ll::mod::NativeMod& self) {
    if (companion::api::ApiVersion != 1) {
        self.getLogger().warn("Unexpected MyCompanion API version: {}", companion::api::ApiVersion);
        return false;
    }

    return true;
}
```

### Optional service via ServiceManager (soft dependency)

Use `companion::api::CompanionService` when MyCompanion is optional. You only need the staged headers (`bin/include/` or `include/` from the release archive) — no link against `MyCompanion.lib`.

> **Custom component registration with soft dependencies:** Header-only soft consumers (not linking `MyCompanion.lib`) should use `registerCustomComponent(CustomComponentDescriptor)`. Subclassing `companion::ItemComponent` and calling `registerComponent(std::unique_ptr<ItemComponent>)` requires linking against `MyCompanion.lib`.

`CompanionService` inherits `ll::service::ServiceImpl<CompanionServiceTag, ApiVersion>`, so LeviLamina's `ServiceManager` enforces ABI/version matching automatically against `ApiVersion`.

If MyCompanion is unloaded while your mod holds a `std::shared_ptr<CompanionService>`, every method on the invalidated service safely returns an error, `false`, `std::nullopt`, or an empty value.

#### One-shot lookup (`getService`)

```cpp
#include <companion/api/Service.h>

#include <ll/api/service/ServiceManager.h>

#include <memory>

static std::shared_ptr<companion::api::CompanionService> getCompanionService() {
    auto result = ll::service::ServiceManager::getInstance().getService<companion::api::CompanionService>();
    if (!result) {
        return nullptr;
    }

    return *result;
}
```

#### Reactive subscription (`subscribeService`) with cleanup

`subscribeService` invokes your callback immediately if the service is already registered, again when MyCompanion registers it, and with `nullptr` when MyCompanion unregisters it. Always store the returned `ll::event::ListenerPtr` and remove it in `disable()`.

```cpp
#include <companion/api/Service.h>

#include <ll/api/event/EventBus.h>
#include <ll/api/event/ListenerBase.h>
#include <ll/api/service/ServiceManager.h>

#include <memory>

namespace mymod {

class CompanionBridge final {
public:
    void enable() {
        mServiceListener =
            ll::service::ServiceManager::getInstance().subscribeService<companion::api::CompanionService>(
                [this](std::shared_ptr<companion::api::CompanionService> const& service) { mService = service; }
            );
    }

    void disable() {
        if (mServiceListener) {
            ll::event::EventBus::getInstance().removeListener(mServiceListener);
            mServiceListener.reset();
        }

        mService.reset();
    }

    [[nodiscard]] bool giveStarterBlade(Player& player) const {
        if (!mService) {
            return false;
        }

        auto given = mService->giveItem(
            player,
            "minecraft:diamond_sword",
            1,
            0,
            R"([custom_name="Starter Blade",rarity=uncommon,unbreakable={}])"
        );

        return given.has_value();
    }

private:
    ll::event::ListenerPtr                           mServiceListener;
    std::shared_ptr<companion::api::CompanionService> mService;
};

} // namespace mymod
```

#### `CompanionService` virtual methods

| Group | Methods |
|---|---|
| Version | `getApiVersion()` |
| Registry & inspection | `isRegistered(id)`, `listRegisteredIds()`, `normalizeComponentId(id)` |
| Custom components | `registerCustomComponent(descriptor)`, `registerComponent(component)`, `unregisterCustomComponent(token)` |
| Stack inspection | `hasComponent(stack, id)`, `getComponentNbt(stack, id)`, `getAllComponentsNbt(stack)`, `getComponentSnbt(stack, id)`, `getAllComponentsSnbt(stack)`, `matchesComponent(stack, id, expected)`, `matchesPredicate(stack, predicate)` |
| Mutations | `setComponentNbt(stack, id, raw)`, `setComponentSnbt(stack, id, snbtValue)`, `setComponentJson(stack, id, jsonValue)`, `removeComponent(stack, id)`, `clearAllComponents(stack)` |
| Patches & items | `applyPatchNbt(stack, patch)`, `applyPatchSnbt(stack, snbt)`, `applyPatchJson(stack, patch)`, `createItemStack(itemId, count, aux, patchSnbt)`, `giveItem(player, itemId, count, aux, patchSnbt)` |
| Utilities | `formatTextComponent(text, italicDefault)`, `formatTextComponentSnbt(snbtOrJson, italicDefault)`, `isValidIdentifier(id)`, `jsonToNbt(value)`, `nbtToJson(value)`, `parseCommandComponentSyntax(bracketList)` |

## Header overview

| Header | Contents |
|---|---|
| `companion/api/CompanionApi.h` | Umbrella header including all six headers below. |
| `companion/api/Export.h` | `MYCOMPANION_API`, `MYCOMPANION_NDAPI`, `companion::api::ApiVersion`. |
| `companion/api/ItemComponents.h` | Registry inspection, universal NBT/SNBT/JSON CRUD, atomic patches, `createItemStack`, `giveItem`, typed accessors for all 40 built-in components, `ItemComponentBuilder`, `edit(stack)`. |
| `companion/api/CustomComponent.h` | `CustomComponentDescriptor`, RAII `ComponentRegistration`, `registerCustomComponent`, `registerComponent`, `registerCustomComponentRaw`, `unregisterCustomComponent`. |
| `companion/api/Events.h` | `ComponentApplyingEvent`, `ComponentAppliedEvent`, `ComponentRemovingEvent`, `ComponentRemovedEvent`, `ComponentPatchAppliedEvent`. |
| `companion/api/Service.h` | `CompanionServiceTag` and pure virtual `CompanionService` interface for soft dependencies. |
| `companion/api/Utilities.h` | Text formatting, identifier validation, JSON/NBT conversion, give-JSON codecs, command bracket-syntax parser. |

## Fluent builder

`companion::api::edit(stack)` returns an `ItemComponentBuilder` that accumulates typed edits, raw NBT/SNBT/JSON edits, and removals into a single patch. Calling `.apply()` validates every entry **before** mutating the stack, applies them atomically as a patch, and publishes lifecycle events (including `ComponentPatchAppliedEvent`).

> **Include note:** `companion/api/ItemComponents.h` forward-declares component value structs (such as `Equippable`, `Food`, `Enchantments`, `UseCooldown`, `TooltipDisplay`, etc.). Include the corresponding header from `companion/component/types/` whenever you construct or inspect those types directly.

```cpp
#include <companion/api/CompanionApi.h>
#include <companion/component/types/EnchantmentsComponent.h>
#include <companion/component/types/EquippableComponent.h>
#include <companion/component/types/RarityComponent.h>
#include <companion/component/types/UseCooldownComponent.h>

#include <ll/api/Expected.h>

#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/IntTag.h>
#include <mc/world/item/ItemStack.h>

#include <string>
#include <vector>

static ll::Expected<ItemStack> createRelicBlade() {
    auto created = companion::api::createItemStack("minecraft:diamond_sword", 1);
    if (!created) {
        return ll::forwardError(created.error());
    }

    std::vector<std::string> loreLines{
        R"({"text":"Forged in deep slate","color":"gray","italic":false})",
        R"({"text":"Restores dash energy on strike","color":"aqua","italic":false})",
    };

    companion::Enchantments enchants;
    enchants.mLevels.emplace(Enchant::Type::Sharpness, 5);
    enchants.mLevels.emplace(Enchant::Type::Unbreaking, 3);

    companion::Equippable equippable{
        .slot        = SharedTypes::Legacy::EquipmentSlot::Mainhand,
        .swappable   = true,
        .damageOnHurt = false,
    };

    companion::UseCooldown cooldown{
        .seconds       = 2.5f,
        .cooldownGroup = std::string{"mymod:relic_blade"},
    };

    CompoundTag extraData;
    extraData["tier"] = IntTag{3};

    auto applied = companion::api::edit(*created)
                       .customName(R"({"text":"Stormforged Edge","color":"gold","bold":true,"italic":false})")
                       .lore(loreLines)
                       .rarity(companion::Rarity::Epic)
                       .maxDamage(2500)
                       .unbreakable(true)
                       .enchantmentGlintOverride(true)
                       .enchantments(enchants)
                       .equippable(equippable)
                       .useCooldown(cooldown)
                       .customData(extraData)
                       // Custom components must be registered first (see "Registering custom components" below);
                       // otherwise apply() returns an unknown-component error.
                       .setSnbt("mymod:magic_charge", "50")
                       .remove("repair_cost")
                       .apply();

    if (!applied) {
        return ll::forwardError(applied.error());
    }

    return std::move(*created);
}
```

### `ItemComponentBuilder` utility methods

- `setNbt(std::string_view id, CompoundTagVariant const& raw)`
- `setSnbt(std::string_view id, std::string_view snbtValue)`
- `setJson(std::string_view id, Json::Value const& jsonValue)`
- `remove(std::string_view id)` (leading `'!'` is optional)
- `apply()` -> `ll::Expected<void>` (marked `[[nodiscard]]`; returns the first validation/parse error without modifying the stack)

All 40 built-in components also have matching fluent methods on `ItemComponentBuilder`:
`rarity`, `enchantmentGlintOverride`, `customName` (string or `CompoundTagVariant`), `itemName` (string or `CompoundTagVariant`), `lore`, `maxStackSize`, `maxDamage`, `damage`, `unbreakable(enabled = true)`, `repairCost`, `useCooldown`, `tooltipDisplay`, `glider(enabled = true)`, `equippable`, `profile`, `customData`, `dyedColor`, `enchantments`, `fireworkExplosion`, `fireworks`, `container`, `containerLoot`, `entityData`, `lodestoneTracker`, `compostable`, `cookingFuel`, `consumable`, `food`, `enchantable`, `dye`, `instrument`, `jukeboxPlayable`, `interactAnimation`, `damageResistant`, `damageType`, `deathProtection`, `kineticWeapon`, `customModelData`, `itemModel`, `lock`.

## Typed accessors for all 40 built-in components

All functions below are declared in `companion/api/ItemComponents.h` inside `namespace companion::api`. Every setter returns `ll::Expected<void>` and fires applying/applied events (or removing/removed events when `setUnbreakable(stack, false)` / `setGlider(stack, false)` removes the unit component). Parameter and behavior details for each component ID are documented in [COMPONENTS.md](COMPONENTS.md).

| # | Component ID | Getter | Setter | Value type |
|---|---|---|---|---|
| 1 | `rarity` | `getRarity(stack)` -> `std::optional<Rarity>` | `setRarity(stack, rarity)` | `companion::Rarity` |
| 2 | `enchantment_glint_override` | `getEnchantmentGlintOverride(stack)` -> `std::optional<bool>` | `setEnchantmentGlintOverride(stack, enabled)` | `bool` |
| 3 | `custom_name` | `getCustomName(stack)` -> `std::optional<std::string>` | `setCustomName(stack, textOrJson)` / `setCustomName(stack, raw)` | `std::string_view` / `CompoundTagVariant const&` |
| 4 | `item_name` | `getItemName(stack)` -> `std::optional<std::string>` | `setItemName(stack, textOrJson)` / `setItemName(stack, raw)` | `std::string_view` / `CompoundTagVariant const&` |
| 5 | `lore` | `getLore(stack)` -> `std::vector<std::string>` | `setLore(stack, lines)` | `std::span<std::string const>` |
| 6 | `max_stack_size` | `getMaxStackSize(stack)` -> `std::optional<int>` | `setMaxStackSize(stack, maxStackSize)` | `int` |
| 7 | `max_damage` | `getMaxDamage(stack)` -> `std::optional<int>` | `setMaxDamage(stack, maxDamage)` | `int` |
| 8 | `damage` | `getDamage(stack)` -> `std::optional<int>` | `setDamage(stack, damage)` | `int` |
| 9 | `unbreakable` | `isUnbreakable(stack)` -> `bool` | `setUnbreakable(stack, enabled)` | `bool` |
| 10 | `repair_cost` | `getRepairCost(stack)` -> `std::optional<int>` | `setRepairCost(stack, repairCost)` | `int` |
| 11 | `use_cooldown` | `getUseCooldown(stack)` -> `std::optional<UseCooldown>` | `setUseCooldown(stack, value)` | `companion::UseCooldown` |
| 12 | `tooltip_display` | `getTooltipDisplay(stack)` -> `std::optional<TooltipDisplay>` | `setTooltipDisplay(stack, value)` | `companion::TooltipDisplay` |
| 13 | `glider` | `hasGlider(stack)` -> `bool` | `setGlider(stack, enabled)` | `bool` |
| 14 | `equippable` | `getEquippable(stack)` -> `std::optional<Equippable>` | `setEquippable(stack, value)` | `companion::Equippable` |
| 15 | `profile` | `getProfile(stack)` -> `std::optional<Profile>` | `setProfile(stack, value)` | `companion::Profile` |
| 16 | `custom_data` | `getCustomData(stack)` -> `std::optional<CompoundTag>` | `setCustomData(stack, value)` | `CompoundTag` |
| 17 | `dyed_color` | `getDyedColor(stack)` -> `std::optional<std::uint32_t>` | `setDyedColor(stack, rgb)` | `std::uint32_t` (masked to `0xFFFFFF`) |
| 18 | `enchantments` | `getEnchantments(stack)` -> `std::optional<Enchantments>` | `setEnchantments(stack, value)` | `companion::Enchantments` |
| 19 | `firework_explosion` | `getFireworkExplosion(stack)` -> `std::optional<FireworkExplosion>` | `setFireworkExplosion(stack, value)` | `companion::FireworkExplosion` |
| 20 | `fireworks` | `getFireworks(stack)` -> `std::optional<Fireworks>` | `setFireworks(stack, value)` | `companion::Fireworks` |
| 21 | `container` | `getContainer(stack)` -> `std::optional<ContainerContents>` | `setContainer(stack, value)` | `companion::ContainerContents` |
| 22 | `container_loot` | `getContainerLoot(stack)` -> `std::optional<ContainerLoot>` | `setContainerLoot(stack, value)` | `companion::ContainerLoot` |
| 23 | `entity_data` | `getEntityData(stack)` -> `std::optional<EntityData>` | `setEntityData(stack, value)` | `companion::EntityData` |
| 24 | `lodestone_tracker` | `getLodestoneTracker(stack)` -> `std::optional<LodestoneTracker>` | `setLodestoneTracker(stack, value)` | `companion::LodestoneTracker` |
| 25 | `compostable` | `getCompostable(stack)` -> `std::optional<Compostable>` | `setCompostable(stack, value)` | `companion::Compostable` |
| 26 | `cooking_fuel` | `getCookingFuel(stack)` -> `std::optional<CookingFuel>` | `setCookingFuel(stack, value)` | `companion::CookingFuel` |
| 27 | `consumable` | `getConsumable(stack)` -> `std::optional<Consumable>` | `setConsumable(stack, value)` | `companion::Consumable` |
| 28 | `food` | `getFood(stack)` -> `std::optional<Food>` | `setFood(stack, value)` | `companion::Food` |
| 29 | `enchantable` | `getEnchantable(stack)` -> `std::optional<Enchantable>` | `setEnchantable(stack, value)` | `companion::Enchantable` |
| 30 | `dye` | `getDye(stack)` -> `std::optional<ItemColor>` | `setDye(stack, color)` | `ItemColor` |
| 31 | `instrument` | `getInstrument(stack)` -> `std::optional<Instrument>` | `setInstrument(stack, value)` | `companion::Instrument` |
| 32 | `jukebox_playable` | `getJukeboxPlayable(stack)` -> `std::optional<JukeboxSong>` | `setJukeboxPlayable(stack, value)` | `companion::JukeboxSong` |
| 33 | `interact_animation` | `getInteractAnimation(stack)` -> `std::optional<InteractAnimation>` | `setInteractAnimation(stack, value)` | `companion::InteractAnimation` |
| 34 | `damage_resistant` | `getDamageResistant(stack)` -> `std::optional<DamageResistance>` | `setDamageResistant(stack, value)` | `companion::DamageResistance` |
| 35 | `damage_type` | `getDamageType(stack)` -> `std::optional<SharedTypes::Legacy::ActorDamageCause>` | `setDamageType(stack, cause)` | `SharedTypes::Legacy::ActorDamageCause` |
| 36 | `death_protection` | `getDeathProtection(stack)` -> `std::optional<DeathProtection>` | `setDeathProtection(stack, value)` | `companion::DeathProtection` |
| 37 | `kinetic_weapon` | `getKineticWeapon(stack)` -> `std::optional<KineticWeapon>` | `setKineticWeapon(stack, value)` | `companion::KineticWeapon` |
| 38 | `custom_model_data` | `getCustomModelData(stack)` -> `std::optional<CustomModelData>` | `setCustomModelData(stack, value)` | `companion::CustomModelData` |
| 39 | `item_model` | `getItemModel(stack)` -> `std::optional<std::string>`, `getEffectiveItemModel(stack)` -> `std::string` | `setItemModel(stack, modelId)` | `std::string_view` |
| 40 | `lock` | `getLock(stack)` -> `std::optional<ItemPredicate>` | `setLock(stack, value)` | `companion::ItemPredicate` |

## Universal NBT, SNBT, and JSON access

These functions work uniformly on all 40 built-in components and any registered custom component.

### Registry and inspection

| Function | Return type | Description |
|---|---|---|
| `isRegistered(std::string_view id)` | `bool` | Checks whether a built-in or custom component ID is registered. |
| `listRegisteredIds()` | `std::vector<std::string>` | Lists all registered component IDs (built-ins without prefix; custom components with their namespace). |
| `normalizeComponentId(std::string_view id)` | `std::optional<std::string>` | Validates and normalizes an ID (`minecraft:` and `mycompanion:` prefixes are stripped; custom namespaces are preserved). |
| `hasComponent(ItemStackBase const& stack, std::string_view id)` | `bool` | Returns `true` if the component is present via `readValue` or stored NBT. |
| `getComponentNbt(ItemStackBase const& stack, std::string_view id)` | `std::optional<CompoundTagVariant>` | Reads the component's NBT snapshot (including native-backed values). |
| `getComponentSnbt(ItemStackBase const& stack, std::string_view id)` | `std::optional<std::string>` | Same as `getComponentNbt`, formatted as minimized SNBT. |
| `getAllComponentsNbt(ItemStackBase const& stack)` | `CompoundTag` | Returns all components on the stack (including Bedrock native `can_place_on`, `can_destroy`, `item_lock`, and `keep_on_death` when present). |
| `getAllComponentsSnbt(ItemStackBase const& stack)` | `std::string` | Same as `getAllComponentsNbt`, formatted as minimized SNBT. |
| `matchesComponent(ItemStackBase const& stack, std::string_view id, CompoundTagVariant const& expected)` | `ll::Expected<bool>` | Normalizes `expected` and checks whether the stack's component matches it without mutating the stack. |
| `matchesPredicate(ItemStackBase const& stack, ItemPredicate const& predicate)` | `bool` | Evaluates a full `ItemPredicate` (the same matcher used by `lock`). |

### Mutations and removal

| Function | Return type | Description |
|---|---|---|
| `setComponentNbt(ItemStackBase& stack, std::string_view id, CompoundTagVariant const& raw)` | `ll::Expected<void>` | Validates via `normalize`, fires `ComponentApplyingEvent` (cancellable), applies, then fires `ComponentAppliedEvent`. |
| `setComponentSnbt(ItemStackBase& stack, std::string_view id, std::string_view snbtValue)` | `ll::Expected<void>` | Parses SNBT value and forwards to `setComponentNbt`. |
| `setComponentJson(ItemStackBase& stack, std::string_view id, Json::Value const& jsonValue)` | `ll::Expected<void>` | Converts `Json::Value` to NBT and forwards to `setComponentNbt`. |
| `removeComponent(ItemStackBase& stack, std::string_view id)` | `ll::Expected<bool>` | Returns `false` if absent. Otherwise fires `ComponentRemovingEvent` (cancellable), removes, fires `ComponentRemovedEvent`, and returns `true` if removed. |
| `clearAllComponents(ItemStackBase& stack)` | `std::size_t` | Removes all present registered components (firing removing/removed events). Unknown (unregistered) keys under `mycompanion:components` are stripped directly without publishing `ComponentRemovingEvent` / `ComponentRemovedEvent`. Returns the removed count. |

### Atomic patches, item creation, and giving

A patch is parsed and validated in full before any change is made to the target stack. Prefix a key with `'!'` to remove that component (for example `{"!damage": 1}` in NBT or `[!damage]` in bracket syntax).

| Function | Return type | Description |
|---|---|---|
| `applyPatchNbt(ItemStackBase& stack, CompoundTag const& patch)` | `ll::Expected<void>` | Parses, validates, and atomically applies a `CompoundTag` patch. Fires per-component events and `ComponentPatchAppliedEvent` if anything changed. |
| `applyPatchSnbt(ItemStackBase& stack, std::string_view snbt)` | `ll::Expected<void>` | Accepts either compound SNBT (`{rarity:"epic",glider:{}}`) or command bracket syntax (`[rarity=epic,glider={},!damage]`). |
| `applyPatchJson(ItemStackBase& stack, Json::Value const& patch)` | `ll::Expected<void>` | Converts a JSON object to `CompoundTag` and forwards to `applyPatchNbt`. |
| `createItemStack(std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {})` | `ll::Expected<ItemStack>` | Creates an `ItemStack` (`count` in `1..255`), applies optional `patchSnbt`, and returns the configured stack. |
| `giveItem(Player& player, std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {})` | `ll::Expected<ItemStack>` | Creates the item, splits across the item's effective max stack size (respecting `max_stack_size`), adds to the player's inventory (dropping overflow server-side), syncs inventory, and returns a template stack. |

```cpp
#include <companion/api/CompanionApi.h>

#include <mc/world/actor/player/Player.h>

static bool grantSupplyKit(Player& player) {
    auto res = companion::api::giveItem(
        player,
        "minecraft:gold_ingot",
        16,
        0,
        R"([consumable={consume_seconds:1.5f},food={nutrition:6,saturation:4.0f,can_always_eat:true}])"
    );

    if (!res) {
        return false;
    }

    auto patchRes = companion::api::applyPatchSnbt(*res, R"({rarity:"rare",!damage})");
    return patchRes.has_value();
}
```

## Registering custom components

Custom components participate everywhere built-in components do: `/give`, `/replaceitem`, `/data`, `ComponentPatch`, `edit(stack)`, `getAllComponentsNbt`, `matchesComponent`, and lifecycle events.

Identifier rules (`isValidIdentifier`):
- Format: `namespace:path` or `path` (custom mods should always use their own namespace, such as `mymod:magic_charge`).
- Allowed characters: namespace `[a-z0-9_.-]`, path `[a-z0-9_.-/]`, at most one `:`, neither part empty.
- The `minecraft:` and `mycompanion:` prefixes are stripped during normalization; custom namespaces are preserved in full.

### Descriptor-based registration with RAII

`CustomComponentDescriptor` lets you register a component without defining a subclass:

```cpp
struct CustomComponentDescriptor {
    std::string id;

    std::function<ll::Expected<CompoundTagVariant>(CompoundTagVariant const&)> normalize;
    std::function<void(ItemStackBase&, CompoundTagVariant const&)>             apply;
    std::function<void(ItemStackBase&)>                                        remove;
    std::function<std::optional<CompoundTagVariant>(ItemStackBase const&)>     readValue;
    std::function<bool(ItemStackBase const&, CompoundTagVariant const&)>       matchesValue;
};
```

Leaving callbacks empty selects sensible defaults:
- `normalize`: passes `raw` through unchanged.
- `apply` / `remove`: stores/removes the normalized tag under `mUserData["mycompanion:components"][<id>]`.
- `readValue`: reads the stored tag from `mUserData["mycompanion:components"][<id>]`.
- `matchesValue`: normalizes `readValue(stack)` and compares it for NBT equality with `expected`.

`registerCustomComponent` returns `ll::Expected<ComponentRegistration>`. `ComponentRegistration` is a move-only RAII handle that automatically unregisters the component in its destructor (or immediately when `.reset()` is called).

```cpp
#include <companion/api/CompanionApi.h>
#include <companion/component/util/NbtUtils.h>

#include <ll/api/Expected.h>

#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/deps/nbt/IntTag.h>

namespace mymod {

class CustomComponents final {
public:
    bool enable() {
        companion::api::CustomComponentDescriptor descriptor{
            .id        = "mymod:magic_charge",
            .normalize = [](CompoundTagVariant const& raw) -> ll::Expected<CompoundTagVariant> {
                auto const parsed = companion::nbt::asInteger(raw);
                if (!parsed) {
                    return ll::makeStringError("mymod:magic_charge must be an integer in [0, 1000]");
                }

                if (*parsed < 0 || *parsed > 1000) {
                    return ll::makeStringError("mymod:magic_charge must be in range 0..1000");
                }

                return CompoundTagVariant{IntTag{static_cast<int>(*parsed)}};
            },
        };

        auto registered = companion::api::registerCustomComponent(std::move(descriptor));
        if (!registered) {
            return false;
        }

        mMagicCharge = std::move(*registered);
        return true;
    }

    void disable() { mMagicCharge.reset(); }

private:
    companion::api::ComponentRegistration mMagicCharge;
};

} // namespace mymod
```

Once registered, players and commands can use it immediately:

```mcfunction
/give @s amethyst_shard[mymod:magic_charge=75]
/give @s amethyst_shard[!mymod:magic_charge]
```

If you are using `CompanionService` (soft dependency) or managing tokens manually, use `registerCustomComponentRaw(descriptor)` (returns `ll::Expected<std::uint64_t>`) and `unregisterCustomComponent(token)`.

### Subclassing `ItemComponent` and intermediate bases

For richer components with static typed helpers, inherit from `companion::ItemComponent` or one of the intermediate bases in `companion/component/ItemComponent.h`:

| Base class | Accepted value | Notes |
|---|---|---|
| `companion::ItemComponent` | Custom | Override `getId()` and `normalize()`; optionally override `apply()`, `remove()`, `readValue()`, `matchesValue()`. Use protected static `read(stack, id)` to inspect stored NBT. |
| `companion::UnitComponent` | Empty compound `{}` | Provides `final` `normalize()` and static `isPresent(stack, id)`. |
| `companion::IntRangeComponent` | Integer in `[min, max]` | Construct with `(min, max)`; provides `final` `normalize()` and static `readInt(stack, id)`. |
| `companion::BoolComponent` | Boolean (`ByteTag` `0`/`1`) | Provides `final` `normalize()` and static `readBool(stack, id)`. |
| `companion::TextValueComponent` | String / text compound / list | Provides `final` `normalize()` for JSON/SNBT text components. |

```cpp
#include <companion/api/CompanionApi.h>
#include <companion/component/ItemComponent.h>

#include <memory>
#include <optional>
#include <string_view>

namespace mymod {

class SoulBoundComponent final : public companion::UnitComponent {
public:
    static constexpr std::string_view Id = "mymod:soul_bound";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    [[nodiscard]] static bool has(ItemStackBase const& stack) { return isPresent(stack, Id); }
};

class ChargeLevelComponent final : public companion::IntRangeComponent {
public:
    static constexpr std::string_view Id = "mymod:charge_level";

    ChargeLevelComponent() : IntRangeComponent(0, 10) {}

    [[nodiscard]] std::string_view getId() const override { return Id; }

    [[nodiscard]] static std::optional<int> get(ItemStackBase const& stack) { return readInt(stack, Id); }
};

static ll::Expected<companion::api::ComponentRegistration> registerChargeLevel() {
    return companion::api::registerComponent(std::make_unique<ChargeLevelComponent>());
}

} // namespace mymod
```

Store the returned `ComponentRegistration` and call `.reset()` in your mod's `disable()` method.

## Lifecycle events

MyCompanion publishes events through `ll::event::EventBus`. All event classes are defined in `companion/api/Events.h` inside `namespace companion::api`.

| Event | Cancellable | Accessors | When published |
|---|---|---|---|
| `ComponentApplyingEvent` | Yes | `stack()`, `componentId()`, `value()` | After validation, right before a component is applied via API or patch. Calling `event.cancel()` skips applying that component. |
| `ComponentAppliedEvent` | No | `stack()`, `componentId()`, `value()` | Right after a component is applied. |
| `ComponentRemovingEvent` | Yes | `stack()`, `componentId()` | Right before a component is removed via `removeComponent`, `clearAllComponents`, or patch removal (`!id`). Calling `event.cancel()` skips removal. |
| `ComponentRemovedEvent` | No | `stack()`, `componentId()` | Right after a component is removed. |
| `ComponentPatchAppliedEvent` | No | `stack()`, `appliedCount()`, `removedCount()` | At the end of `applyPatch*` / `edit(stack).apply()` when at least one component was actually applied or removed. |

```cpp
#include <companion/api/Events.h>

#include <ll/api/event/EventBus.h>
#include <ll/api/event/ListenerBase.h>

namespace mymod {

class ComponentGuard final {
public:
    void enable() {
        auto& bus = ll::event::EventBus::getInstance();

        mApplyingListener = bus.emplaceListener<companion::api::ComponentApplyingEvent>(
            [](companion::api::ComponentApplyingEvent& event) {
                if (event.componentId() == "glider") {
                    event.cancel();
                }
            }
        );

        mPatchListener = bus.emplaceListener<companion::api::ComponentPatchAppliedEvent>(
            [](companion::api::ComponentPatchAppliedEvent& event) {
                // Observe batch result: event.appliedCount(), event.removedCount().
                if (event.appliedCount() == 0 && event.removedCount() == 0) {
                    return;
                }
            }
        );
    }

    void disable() {
        auto& bus = ll::event::EventBus::getInstance();

        if (mApplyingListener) {
            bus.removeListener(mApplyingListener);
            mApplyingListener.reset();
        }

        if (mPatchListener) {
            bus.removeListener(mPatchListener);
            mPatchListener.reset();
        }
    }

private:
    ll::event::ListenerPtr mApplyingListener;
    ll::event::ListenerPtr mPatchListener;
};

} // namespace mymod
```

> **Note:** `componentId()` returns the normalized ID (`"glider"` for built-ins, `"mymod:magic_charge"` for custom-namespaced components). Do not cache `componentId()` or `value()` references past the listener call.

## Utilities

Declared in `companion/api/Utilities.h` inside `namespace companion::api`:

| Function | Description |
|---|---|
| `formatTextComponent(CompoundTagVariant const& text, bool italicDefault = true)` | Formats a validated text-component NBT value into a Bedrock legacy string (`§` codes). When `italicDefault` is `false`, prepends `§r` if needed. |
| `formatTextComponentSnbt(std::string_view snbtOrJson, bool italicDefault = true)` | Parses and validates an SNBT or JSON text component and formats it as a Bedrock legacy string. Returns `ll::Expected<std::string>`. |
| `isValidIdentifier(std::string_view id)` | Validates a Java-style resource location (`namespace:path` or `path`). |
| `jsonToNbt(Json::Value const& value)` | Converts a `Json::Value` to `CompoundTagVariant` (returns an empty variant on conversion failure). |
| `nbtToJson(CompoundTagVariant const& value)` | Converts a `CompoundTagVariant` to `Json::Value`. |
| `encodeComponentsForGiveJson(CompoundTag const& components)` | Encodes a component patch `CompoundTag` into MyCompanion's `/give` JSON format. *(Direct DLL API only.)* |
| `decodeComponentsFromGiveJson(Json::Value const& root)` | Decodes MyCompanion's `/give` JSON back into a component patch `CompoundTag`. *(Direct DLL API only.)* |
| `parseCommandComponentSyntax(std::string_view bracketList)` | Parses command bracket syntax (`[rarity=epic,custom_name="Blade",!damage]`, with or without outer brackets) into a patch `CompoundTag`. |

## Thread safety and lifecycle notes

- **Main thread only for item mutations and registration:** Reading and modifying Bedrock `ItemStackBase` objects, calling `giveItem`, dispatching `ll::event::EventBus` events, and calling `createItemStack` must happen on the Bedrock main thread (server thread on BDS, game thread on client). `registerCustomComponent`, `unregisterCustomComponent`, and `ComponentRegistry` are also not thread-safe and must be called from the main game thread (or externally synchronized).
- **Unregister custom components in `disable()`:** Hold every `ComponentRegistration` as a member of your mod and call `.reset()` (or let it destroy) during `disable()`, **before** your DLL unloads. This prevents dangling `std::function` targets or vtable pointers inside `ComponentRegistry`.
- **Clean up raw tokens and listeners:** When using `registerCustomComponentRaw`, `subscribeService`, or `EventBus::emplaceListener`, always pair registration in `enable()` with unregistration (`unregisterCustomComponent` / `EventBus::removeListener`) in `disable()`.
- **Service invalidation:** When consuming `CompanionService` as a soft dependency, handle `service == nullptr` in your `subscribeService` callback and check `ll::Expected` results on every call in case MyCompanion is unloaded or reloaded.
- **No dangling callback references:** Event listeners receive `std::string_view` and `CompoundTagVariant const&` referencing temporary objects valid only for the duration of the event dispatch. Copy values if you need to store them.
