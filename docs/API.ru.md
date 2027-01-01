[![Английский](https://custom-icon-badges.demolab.com/badge/-Английский-green?style=for-the-badge)](API.md) [![Русский](https://custom-icon-badges.demolab.com/badge/-Русский-gray?style=for-the-badge)](API.ru.md)

[Назад к README](../README.ru.md) · [Справочник компонентов](COMPONENTS.ru.md)

# API разработчика MyCompanion

MyCompanion предоставляет C++20 API для чтения, записи, валидации, атомарных патчей и расширения компонентов предметов в стиле Java Edition на объектах Minecraft Bedrock `ItemStackBase`.

Все публичные символы API находятся в пространстве имён `companion::api` (структуры значений и базовые классы компонентов — в `companion`). Подготовленные для SDK заголовки располагаются в `bin/include/companion/api/` (или `include/companion/api/` в релизных архивах; исходные заголовки — в `src/common/common/companion/api/`), общий заголовок — `companion/api/CompanionApi.h`.

## Содержание

- [Способы интеграции](#способы-интеграции)
  - [Прямой C++ DLL API (жёсткая зависимость)](#прямой-c-dll-api-жёсткая-зависимость)
  - [Опциональный сервис через ServiceManager (мягкая зависимость)](#опциональный-сервис-через-servicemanager-мягкая-зависимость)
- [Обзор заголовков](#обзор-заголовков)
- [Fluent-билдер](#fluent-билдер)
- [Типизированные аксессоры для всех 40 встроенных компонентов](#типизированные-аксессоры-для-всех-40-встроенных-компонентов)
- [Универсальный доступ через NBT, SNBT и JSON](#универсальный-доступ-через-nbt-snbt-и-json)
  - [Реестр и чтение](#реестр-и-чтение)
  - [Изменение и удаление](#изменение-и-удаление)
  - [Атомарные патчи, создание и выдача предметов](#атомарные-патчи-создание-и-выдача-предметов)
- [Регистрация пользовательских компонентов](#регистрация-пользовательских-компонентов)
  - [Регистрация по дескриптору с RAII](#регистрация-по-дескриптору-с-raii)
  - [Наследование от ItemComponent и промежуточных баз](#наследование-от-itemcomponent-и-промежуточных-баз)
- [События жизненного цикла](#события-жизненного-цикла)
- [Утилиты](#утилиты)
- [Потокобезопасность и жизненный цикл](#потокобезопасность-и-жизненный-цикл)

## Способы интеграции

MyCompanion поддерживает два варианта подключения. Выбери тот, который соответствует тому, является ли MyCompanion обязательной зависимостью твоего мода.

| Характеристика | Прямой C++ DLL API | `CompanionService` (`ServiceManager`) |
|---|---|---|
| Тип зависимости | Жёсткая (линковка с `MyCompanion.lib`) | Мягкая (только заголовок, без `.lib`) |
| Основной заголовок | `<companion/api/CompanionApi.h>` | `<companion/api/Service.h>` |
| Если MyCompanion отсутствует | Мод не загрузится | Мод загрузится; запрос сервиса вернёт ошибку/`nullptr` |
| Типизированные аксессоры и `edit(stack)` | Да | Нет (используй методы NBT / SNBT / JSON) |
| События жизненного цикла (`EventBus`) | Да | Нет |
| RAII-обёртка `ComponentRegistration` | Да | Сырой токен `std::uint64_t` + `unregisterCustomComponent` |
| Кодеки JSON для `/give` | Да | Нет |
| Регистрация кастомных компонентов | Да | Да |
| Универсальные операции, патчи, `createItemStack`, `giveItem`, утилиты | Да | Да |

### Прямой C++ DLL API (жёсткая зависимость)

Используй прямой DLL API, если твой мод требует наличия MyCompanion.

1. Укажи зависимость в `lip.toml`:

   ```toml
   [variants."".deps]
   "github.com/LordBombardir/MyCompanion" = ">=26.60.0 <26.61.0"
   ```

2. Добавь каталог заголовков подготовленного SDK и слинкуй библиотеку импорта `MyCompanion.lib`:

   | Артефакт | Локальная сборка `xmake` | Релизный архив |
   |---|---|---|
   | Заголовки | `bin/include/` | `include/` |
   | Библиотека импорта | `bin/lib/MyCompanion.lib` | `lib/MyCompanion.lib` |
   | Библиотека времени выполнения | `bin/MyCompanion/MyCompanion.dll` | `MyCompanion/MyCompanion.dll` |

   Релизные архивы `server` и `client` содержат `.lib` и `.dll` для соответствующей стороны. При установке через `lip` устанавливается только `MyCompanion/` (сам мод); каталоги SDK `include/` и `lib/` берутся из релизного архива или локальной сборки.
   Сборка ориентирована на **Windows x64**, **LeviLamina 26.60.14** и **C++20** с `_HAS_CXX23=1`.

3. Подключи общий заголовок:

   ```cpp
   #include <companion/api/CompanionApi.h>
   ```

4. **Не определяй** `MYCOMPANION_EXPORT` в сторонних модах. `companion/api/Export.h` переключается автоматически:

   - `MYCOMPANION_API` раскрывается в `LL_SHARED_EXPORT` при сборке MyCompanion и в `LL_SHARED_IMPORT` у потребителей.
   - `MYCOMPANION_NDAPI` раскрывается в `[[nodiscard]] MYCOMPANION_API`.
   - Текущая версия API: `companion::api::ApiVersion == 1` (`inline constexpr std::uint32_t ApiVersion = 1`).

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

### Опциональный сервис через ServiceManager (мягкая зависимость)

Используй `companion::api::CompanionService`, если MyCompanion необязателен. Достаточно подключить подготовленные заголовки (`bin/include/` или `include/` из релизного архива) — линковка с `MyCompanion.lib` не требуется.

> **Регистрация кастомных компонентов при мягкой зависимости:** header-only потребители (без линковки с `MyCompanion.lib`) должны использовать `registerCustomComponent(CustomComponentDescriptor)`. Наследование от `companion::ItemComponent` и вызов `registerComponent(std::unique_ptr<ItemComponent>)` требуют линковки с `MyCompanion.lib`.

`CompanionService` наследует `ll::service::ServiceImpl<CompanionServiceTag, ApiVersion>`, поэтому `ServiceManager` LeviLamina автоматически проверяет совместимость по `ApiVersion`.

Если MyCompanion будет выгружен, пока твой мод удерживает `std::shared_ptr<CompanionService>`, все методы инвалидированного сервиса безопасно вернут ошибку, `false`, `std::nullopt` или пустое значение.

#### Однократный запрос (`getService`)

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

#### Подписка (`subscribeService`) с отпиской

`subscribeService` вызывает обработчик сразу, если сервис уже зарегистрирован, повторно при регистрации со стороны MyCompanion и с `nullptr` при отмене регистрации. Обязательно сохраняй возвращённый `ll::event::ListenerPtr` и удаляй его в `disable()`.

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
    ll::event::ListenerPtr                            mServiceListener;
    std::shared_ptr<companion::api::CompanionService> mService;
};

} // namespace mymod
```

#### Виртуальные методы `CompanionService`

| Группа | Методы |
|---|---|
| Версия | `getApiVersion()` |
| Реестр и проверки | `isRegistered(id)`, `listRegisteredIds()`, `normalizeComponentId(id)` |
| Кастомные компоненты | `registerCustomComponent(descriptor)`, `registerComponent(component)`, `unregisterCustomComponent(token)` |
| Чтение со стака | `hasComponent(stack, id)`, `getComponentNbt(stack, id)`, `getAllComponentsNbt(stack)`, `getComponentSnbt(stack, id)`, `getAllComponentsSnbt(stack)`, `matchesComponent(stack, id, expected)`, `matchesPredicate(stack, predicate)` |
| Изменение и удаление | `setComponentNbt(stack, id, raw)`, `setComponentSnbt(stack, id, snbtValue)`, `setComponentJson(stack, id, jsonValue)`, `removeComponent(stack, id)`, `clearAllComponents(stack)` |
| Патчи и предметы | `applyPatchNbt(stack, patch)`, `applyPatchSnbt(stack, snbt)`, `applyPatchJson(stack, patch)`, `createItemStack(itemId, count, aux, patchSnbt)`, `giveItem(player, itemId, count, aux, patchSnbt)` |
| Утилиты | `formatTextComponent(text, italicDefault)`, `formatTextComponentSnbt(snbtOrJson, italicDefault)`, `isValidIdentifier(id)`, `jsonToNbt(value)`, `nbtToJson(value)`, `parseCommandComponentSyntax(bracketList)` |

## Обзор заголовков

| Заголовок | Содержимое |
|---|---|
| `companion/api/CompanionApi.h` | Общий заголовок, включающий все шесть заголовков ниже. |
| `companion/api/Export.h` | `MYCOMPANION_API`, `MYCOMPANION_NDAPI`, `companion::api::ApiVersion`. |
| `companion/api/ItemComponents.h` | Проверки реестра, универсальный CRUD через NBT/SNBT/JSON, атомарные патчи, `createItemStack`, `giveItem`, типизированные аксессоры для всех 40 компонентов, `ItemComponentBuilder`, `edit(stack)`. |
| `companion/api/CustomComponent.h` | `CustomComponentDescriptor`, RAII `ComponentRegistration`, `registerCustomComponent`, `registerComponent`, `registerCustomComponentRaw`, `unregisterCustomComponent`. |
| `companion/api/Events.h` | `ComponentApplyingEvent`, `ComponentAppliedEvent`, `ComponentRemovingEvent`, `ComponentRemovedEvent`, `ComponentPatchAppliedEvent`. |
| `companion/api/Service.h` | `CompanionServiceTag` и чисто виртуальный интерфейс `CompanionService` для мягких зависимостей. |
| `companion/api/Utilities.h` | Форматирование текста, проверка идентификаторов, конвертация JSON/NBT, кодеки JSON для `/give`, парсер синтаксиса квадратных скобок. |

## Fluent-билдер

`companion::api::edit(stack)` возвращает `ItemComponentBuilder`, который накапливает типизированные изменения, сырые NBT/SNBT/JSON-правки и удаления в единый патч. Вызов `.apply()` валидирует все записи **до** изменения стака, применяет их атомарно и публикует события жизненного цикла (включая `ComponentPatchAppliedEvent`).

> **Примечание по `#include`:** `companion/api/ItemComponents.h` содержит предварительные объявления структур значений (таких как `Equippable`, `Food`, `Enchantments`, `UseCooldown`, `TooltipDisplay` и др.). При создании или чтении этих типов напрямую подключай соответствующий заголовок из `companion/component/types/`.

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
        R"({"text":"Выкован в глубинном сланце","color":"gray","italic":false})",
        R"({"text":"Восстанавливает энергию рывка при ударе","color":"aqua","italic":false})",
    };

    companion::Enchantments enchants;
    enchants.mLevels.emplace(Enchant::Type::Sharpness, 5);
    enchants.mLevels.emplace(Enchant::Type::Unbreaking, 3);

    companion::Equippable equippable{
        .slot         = SharedTypes::Legacy::EquipmentSlot::Mainhand,
        .swappable    = true,
        .damageOnHurt = false,
    };

    companion::UseCooldown cooldown{
        .seconds       = 2.5f,
        .cooldownGroup = std::string{"mymod:relic_blade"},
    };

    CompoundTag extraData;
    extraData["tier"] = IntTag{3};

    auto applied = companion::api::edit(*created)
                       .customName(R"({"text":"Клинок бури","color":"gold","bold":true,"italic":false})")
                       .lore(loreLines)
                       .rarity(companion::Rarity::Epic)
                       .maxDamage(2500)
                       .unbreakable(true)
                       .enchantmentGlintOverride(true)
                       .enchantments(enchants)
                       .equippable(equippable)
                       .useCooldown(cooldown)
                       .customData(extraData)
                       // Пользовательские компоненты должны быть зарегистрированы заранее (см. раздел «Регистрация пользовательских компонентов» ниже);
                       // иначе apply() вернёт ошибку неизвестного компонента.
                       .setSnbt("mymod:magic_charge", "50")
                       .remove("repair_cost")
                       .apply();

    if (!applied) {
        return ll::forwardError(applied.error());
    }

    return std::move(*created);
}
```

### Служебные методы `ItemComponentBuilder`

- `setNbt(std::string_view id, CompoundTagVariant const& raw)`
- `setSnbt(std::string_view id, std::string_view snbtValue)`
- `setJson(std::string_view id, Json::Value const& jsonValue)`
- `remove(std::string_view id)` (префикс `'!'` необязателен)
- `apply()` -> `ll::Expected<void>` (помечен `[[nodiscard]]`; возвращает первую ошибку парсинга или валидации без изменения стака)

Для всех 40 встроенных компонентов у `ItemComponentBuilder` есть одноимённые fluent-методы:
`rarity`, `enchantmentGlintOverride`, `customName` (строка или `CompoundTagVariant`), `itemName` (строка или `CompoundTagVariant`), `lore`, `maxStackSize`, `maxDamage`, `damage`, `unbreakable(enabled = true)`, `repairCost`, `useCooldown`, `tooltipDisplay`, `glider(enabled = true)`, `equippable`, `profile`, `customData`, `dyedColor`, `enchantments`, `fireworkExplosion`, `fireworks`, `container`, `containerLoot`, `entityData`, `lodestoneTracker`, `compostable`, `cookingFuel`, `consumable`, `food`, `enchantable`, `dye`, `instrument`, `jukeboxPlayable`, `interactAnimation`, `damageResistant`, `damageType`, `deathProtection`, `kineticWeapon`, `customModelData`, `itemModel`, `lock`.

## Типизированные аксессоры для всех 40 встроенных компонентов

Все функции ниже объявлены в `companion/api/ItemComponents.h` в пространстве имён `companion::api`. Каждый сеттер возвращает `ll::Expected<void>` и публикует события применения (либо события удаления при `setUnbreakable(stack, false)` / `setGlider(stack, false)`). Параметры и особенности каждого компонента описаны в [COMPONENTS.ru.md](COMPONENTS.ru.md).

| # | ID компонента | Геттер | Сеттер | Тип значения |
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
| 17 | `dyed_color` | `getDyedColor(stack)` -> `std::optional<std::uint32_t>` | `setDyedColor(stack, rgb)` | `std::uint32_t` (маскируется до `0xFFFFFF`) |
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

## Универсальный доступ через NBT, SNBT и JSON

Эти функции одинаково работают со всеми 40 встроенными компонентами и с любыми зарегистрированными пользовательскими компонентами.

### Реестр и чтение

| Функция | Возвращаемый тип | Описание |
|---|---|---|
| `isRegistered(std::string_view id)` | `bool` | Проверяет, зарегистрирован ли встроенный или кастомный компонент. |
| `listRegisteredIds()` | `std::vector<std::string>` | Возвращает все зарегистрированные ID (встроенные без префикса; кастомные — со своим пространством имён). |
| `normalizeComponentId(std::string_view id)` | `std::optional<std::string>` | Валидирует и нормализует ID (префиксы `minecraft:` и `mycompanion:` снимаются; пользовательские пространства имён сохраняются). |
| `hasComponent(ItemStackBase const& stack, std::string_view id)` | `bool` | Возвращает `true`, если компонент присутствует через `readValue` или в хранилище NBT. |
| `getComponentNbt(ItemStackBase const& stack, std::string_view id)` | `std::optional<CompoundTagVariant>` | Читает снимок значения компонента в NBT (включая нативные значения Bedrock). |
| `getComponentSnbt(ItemStackBase const& stack, std::string_view id)` | `std::optional<std::string>` | То же, что `getComponentNbt`, в виде минимизированного SNBT. |
| `getAllComponentsNbt(ItemStackBase const& stack)` | `CompoundTag` | Возвращает все компоненты на стаке (включая нативные `can_place_on`, `can_destroy`, `item_lock` и `keep_on_death`, если они заданы). |
| `getAllComponentsSnbt(ItemStackBase const& stack)` | `std::string` | То же, что `getAllComponentsNbt`, в виде минимизированного SNBT. |
| `matchesComponent(ItemStackBase const& stack, std::string_view id, CompoundTagVariant const& expected)` | `ll::Expected<bool>` | Нормализует `expected` и проверяет совпадение со значением на стаке без его изменения. |
| `matchesPredicate(ItemStackBase const& stack, ItemPredicate const& predicate)` | `bool` | Проверяет предикат `ItemPredicate` (та же проверка используется в `lock`). |

### Изменение и удаление

| Функция | Возвращаемый тип | Описание |
|---|---|---|
| `setComponentNbt(ItemStackBase& stack, std::string_view id, CompoundTagVariant const& raw)` | `ll::Expected<void>` | Валидирует через `normalize`, публикует `ComponentApplyingEvent` (отменяемое), применяет и публикует `ComponentAppliedEvent`. |
| `setComponentSnbt(ItemStackBase& stack, std::string_view id, std::string_view snbtValue)` | `ll::Expected<void>` | Парсит значение SNBT и передаёт в `setComponentNbt`. |
| `setComponentJson(ItemStackBase& stack, std::string_view id, Json::Value const& jsonValue)` | `ll::Expected<void>` | Преобразует `Json::Value` в NBT и передаёт в `setComponentNbt`. |
| `removeComponent(ItemStackBase& stack, std::string_view id)` | `ll::Expected<bool>` | Возвращает `false`, если компонента нет. Иначе публикует `ComponentRemovingEvent` (отменяемое), удаляет, публикует `ComponentRemovedEvent` и возвращает `true`. |
| `clearAllComponents(ItemStackBase& stack)` | `std::size_t` | Удаляет все присутствующие зарегистрированные компоненты (с событиями удаления). Неизвестные (незарегистрированные) ключи в `mycompanion:components` удаляются напрямую без публикации `ComponentRemovingEvent` / `ComponentRemovedEvent`. Возвращает количество удалённых записей. |

### Атомарные патчи, создание и выдача предметов

Патч полностью разбирается и валидируется до внесения каких-либо изменений в стак. Чтобы удалить компонент, добавь префикс `'!'` к ключу (например, `{"!damage": 1}` в NBT или `[!damage]` в синтаксисе команд).

| Функция | Возвращаемый тип | Описание |
|---|---|---|
| `applyPatchNbt(ItemStackBase& stack, CompoundTag const& patch)` | `ll::Expected<void>` | Разбирает, валидирует и атомарно применяет патч `CompoundTag`. Публикует события по каждому компоненту и `ComponentPatchAppliedEvent`, если что-то изменилось. |
| `applyPatchSnbt(ItemStackBase& stack, std::string_view snbt)` | `ll::Expected<void>` | Принимает объект SNBT (`{rarity:"epic",glider:{}}`) или синтаксис команд (`[rarity=epic,glider={},!damage]`). |
| `applyPatchJson(ItemStackBase& stack, Json::Value const& patch)` | `ll::Expected<void>` | Конвертирует JSON-объект в `CompoundTag` и передаёт в `applyPatchNbt`. |
| `createItemStack(std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {})` | `ll::Expected<ItemStack>` | Создаёт `ItemStack` (`count` в диапазоне `1..255`), применяет необязательный `patchSnbt` и возвращает готовый стак. |
| `giveItem(Player& player, std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {})` | `ll::Expected<ItemStack>` | Создаёт предмет, разбивает по эффективному максимальному размеру стака (учитывая `max_stack_size`), добавляет в инвентарь (выбрасывая излишек на сервере), синхронизирует инвентарь и возвращает шаблонный стак. |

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

## Регистрация пользовательских компонентов

Кастомные компоненты работают во всех тех же местах, что и встроенные: `/give`, `/replaceitem`, `/data`, `ComponentPatch`, `edit(stack)`, `getAllComponentsNbt`, `matchesComponent` и события жизненного цикла.

Правила идентификаторов (`isValidIdentifier`):
- Формат: `namespace:path` или `path` (сторонним модам следует использовать собственное пространство имён, например `mymod:magic_charge`).
- Допустимые символы: namespace — `[a-z0-9_.-]`, path — `[a-z0-9_.-/]`, не более одного `:`, ни одна часть не пуста.
- Префиксы `minecraft:` и `mycompanion:` отбрасываются при нормализации; пользовательские пространства имён сохраняются целиком.

### Регистрация по дескриптору с RAII

`CustomComponentDescriptor` позволяет зарегистрировать компонент без создания подкласса:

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

Если не задавать часть колбэков, действуют поведения по умолчанию:
- `normalize`: возвращает `raw` без изменений.
- `apply` / `remove`: сохраняет/удаляет тег в `mUserData["mycompanion:components"][<id>]`.
- `readValue`: читает тег из `mUserData["mycompanion:components"][<id>]`.
- `matchesValue`: нормализует `readValue(stack)` и сравнивает на равенство NBT с `expected`.

`registerCustomComponent` возвращает `ll::Expected<ComponentRegistration>`. `ComponentRegistration` — move-only RAII-дескриптор, который автоматически снимает регистрацию компонента в деструкторе (или при вызове `.reset()`).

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

После регистрации компонент сразу доступен в командах:

```mcfunction
/give @s amethyst_shard[mymod:magic_charge=75]
/give @s amethyst_shard[!mymod:magic_charge]
```

При работе через `CompanionService` (мягкая зависимость) или при ручном управлении токеном используй `registerCustomComponentRaw(descriptor)` (возвращает `ll::Expected<std::uint64_t>`) и `unregisterCustomComponent(token)`.

### Наследование от `ItemComponent` и промежуточных баз

Для более сложных компонентов со статическими типизированными методами наследуй `companion::ItemComponent` или одну из промежуточных баз из `companion/component/ItemComponent.h`:

| Базовый класс | Допустимое значение | Особенности |
|---|---|---|
| `companion::ItemComponent` | Произвольное | Переопредели `getId()` и `normalize()`; при необходимости — `apply()`, `remove()`, `readValue()`, `matchesValue()`. Для чтения из хранилища доступен `protected static read(stack, id)`. |
| `companion::UnitComponent` | Пустой объект `{}` | Реализует `final normalize()` и предоставляет `isPresent(stack, id)`. |
| `companion::IntRangeComponent` | Целое в диапазоне `[min, max]` | Конструктор `(min, max)`; реализует `final normalize()` и предоставляет `readInt(stack, id)`. |
| `companion::BoolComponent` | Логическое (`ByteTag` `0`/`1`) | Реализует `final normalize()` и предоставляет `readBool(stack, id)`. |
| `companion::TextValueComponent` | Строка / текстовый объект / список | Реализует `final normalize()` для текстовых компонентов JSON/SNBT. |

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

Сохраняй возвращённый `ComponentRegistration` и вызывай `.reset()` в методе `disable()` своего мода.

## События жизненного цикла

MyCompanion публикует события через `ll::event::EventBus`. Все классы событий объявлены в `companion/api/Events.h` в пространстве имён `companion::api`.

| Событие | Отменяемое | Методы | Когда публикуется |
|---|---|---|---|
| `ComponentApplyingEvent` | Да | `stack()`, `componentId()`, `value()` | После валидации, перед применением компонента через API или патч. Вызов `event.cancel()` отменяет применение этого компонента. |
| `ComponentAppliedEvent` | Нет | `stack()`, `componentId()`, `value()` | Сразу после применения компонента. |
| `ComponentRemovingEvent` | Да | `stack()`, `componentId()` | Перед удалением компонента через `removeComponent`, `clearAllComponents` или удаление в патче (`!id`). Вызов `event.cancel()` отменяет удаление. |
| `ComponentRemovedEvent` | Нет | `stack()`, `componentId()` | Сразу после удаления компонента. |
| `ComponentPatchAppliedEvent` | Нет | `stack()`, `appliedCount()`, `removedCount()` | В конце `applyPatch*` / `edit(stack).apply()`, если был применён или удалён хотя бы один компонент. |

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
                // Итог пакетного патча: event.appliedCount(), event.removedCount().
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

> **Примечание:** `componentId()` возвращает нормализованный ID (`"glider"` для встроенных компонентов, `"mymod:magic_charge"` для кастомных). Не сохраняй ссылки `componentId()` и `value()` за пределами обработчика события.

## Утилиты

Объявлены в `companion/api/Utilities.h` в пространстве имён `companion::api`:

| Функция | Описание |
|---|---|
| `formatTextComponent(CompoundTagVariant const& text, bool italicDefault = true)` | Форматирует проверенный текстовый компонент NBT в legacy-строку Bedrock (`§`-коды). При `italicDefault == false` при необходимости добавляет префикс `§r`. |
| `formatTextComponentSnbt(std::string_view snbtOrJson, bool italicDefault = true)` | Разбирает, валидирует SNBT или JSON текстового компонента и форматирует в legacy-строку Bedrock. Возвращает `ll::Expected<std::string>`. |
| `isValidIdentifier(std::string_view id)` | Проверяет корректность идентификатора ресурса (`namespace:path` или `path`). |
| `jsonToNbt(Json::Value const& value)` | Конвертирует `Json::Value` в `CompoundTagVariant` (при ошибке возвращает пустой вариант). |
| `nbtToJson(CompoundTagVariant const& value)` | Конвертирует `CompoundTagVariant` в `Json::Value`. |
| `encodeComponentsForGiveJson(CompoundTag const& components)` | Кодирует патч `CompoundTag` в JSON-формат команды `/give` MyCompanion. *(Только прямой DLL API.)* |
| `decodeComponentsFromGiveJson(Json::Value const& root)` | Декодирует JSON команды `/give` MyCompanion обратно в `CompoundTag`. *(Только прямой DLL API.)* |
| `parseCommandComponentSyntax(std::string_view bracketList)` | Разбирает синтаксис квадратных скобок (`[rarity=epic,custom_name="Клинок",!damage]`, с внешними скобками или без) в `CompoundTag`-патч. |

## Потокобезопасность и жизненный цикл

- **Только главный поток для мутаций предметов и регистрации:** чтение и изменение объектов `ItemStackBase`, вызовы `giveItem`, `createItemStack` и диспетчеризация событий `ll::event::EventBus` должны выполняться в главном потоке Bedrock (потоке сервера в BDS или игровом потоке клиента). `registerCustomComponent`, `unregisterCustomComponent` и `ComponentRegistry` также не являются потокобезопасными и должны вызываться из главного игрового потока (либо с внешней синхронизацией).
- **Снятие регистрации в `disable()`:** храни каждый `ComponentRegistration` в поле своего мода и вызывай `.reset()` (или давай объекту разрушиться) в `disable()`, **до** выгрузки твоей DLL. Это предотвращает висячие `std::function` и указатели на таблицы виртуальных методов внутри `ComponentRegistry`.
- **Освобождение сырых токенов и слушателей:** при использовании `registerCustomComponentRaw`, `subscribeService` и `EventBus::emplaceListener` всегда снимай регистрацию в `disable()` (`unregisterCustomComponent` / `EventBus::removeListener`).
- **Инвалидация сервиса:** при использовании `CompanionService` как мягкой зависимости обрабатывай `service == nullptr` в колбэке `subscribeService` и проверяй `ll::Expected` на каждом вызове на случай выгрузки или перезагрузки MyCompanion.
- **Время жизни аргументов событий:** обработчики событий получают `std::string_view` и `CompoundTagVariant const&`, действительные только во время диспетчеризации. Если значения нужно сохранить — копируй их.
