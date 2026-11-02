# MyCompanion

Мод для Minecraft Bedrock 26.51.1 и LeviLamina 26.51.7, добавляющий компоненты
отдельным стекам предметов. Формат команд похож на Java Edition; механика, NBT,
идентификаторы сущностей, рецепты и ресурс-паки используют правила Bedrock.

## Команды и совместимость

```mcfunction
/give @s diamond[custom_data={quest:7},max_stack_size=80] 70
/give @s apple[food={nutrition:6,saturation:4.0f}]
/give @s gold_ingot[consumable={},food={nutrition:2,saturation:1.0f}]
/give @s diamond_sword[!enchantments]
```

Компоненты перечисляются внутри `[...]` в SNBT; namespace `minecraft:` можно
опускать. `!id` снимает компонент с создаваемого предмета. Такой же синтаксис
поддерживается в `/replaceitem`. Числовые типы SNBT, массивы и вложенные компоненты
сохраняются при передаче через командный JSON. Некорректное описание отклоняется
до применения всего набора компонентов.

Сервер отвечает за игровые действия, эффекты и состояние предметов. Клиентский мод
нужен для добавленных моделей, Molang-запросов, анимаций и собственного сетевого
представления. Нативные свойства Bedrock не заменяют отсутствующие клиентские
обработчики. Компоненты установленного блока сохраняются только там, где это
реализовано через существующий BlockActor; дополнительные BlockActor не создаются.

## Новые компоненты

В ссылках приведены параметры, ограничения и примеры. Статус проверки механик
ведётся в [PROJECT.md](PROJECT.md): наличие реализации или успешная сборка не
означают, что игровые, сетевые и графические сценарии уже проверены.

| Компонент | Назначение и адаптация под Bedrock |
|---|---|
| [compostable](src/companion/component/types/CompostableComponent.h) | Слои компостера, константа или пять встроенных провайдеров; штатное потребление и автоматизация. |
| [consumable](src/companion/component/types/ConsumableComponent.h) | Время употребления, поза, звук, частицы и серверные эффекты; обычные действия предмета сохраняют приоритет. |
| [container](src/companion/component/types/ContainerComponent.h) | Содержимое существующего контейнера через native `Items`; вложенные предметы с компонентами, без увеличения вместимости. |
| [container_loot](src/companion/component/types/ContainerLootComponent.h) | Отложенная таблица добычи из behavior pack; seed — signed 32-bit. |
| [cooking_fuel](src/companion/component/types/CookingFuelComponent.h) | Время горения и скорость готовки; состояние сохраняется в существующей печи. |
| [custom_data](src/companion/component/types/CustomDataComponent.h) | Изолированный произвольный NBT compound, без перезаписи нативных полей предмета. |
| [custom_model_data](src/companion/component/types/CustomModelDataComponent.h) | Массивы чисел, флагов, строк и RGB для Molang в Bedrock resource pack. |
| [damage_resistant](src/companion/component/types/DamageResistantComponent.h) | Защита выпавшего предмета и прочности брони от заданных групп урона; владельцу иммунитет не даёт. |
| [damage_type](src/companion/component/types/DamageTypeComponent.h) | Нативная причина прямого удара основной рукой, с сохранением атакующего и величины урона. |
| [death_protection](src/companion/component/types/DeathProtectionComponent.h) | Спасение при смертельном уроне с расходованием предмета в руке и заданными эффектами. |
| [dye](src/companion/component/types/DyeComponent.h) | Один из 16 красителей для станка, котла, баннеров, фейерверков, табличек и окрашиваемых мобов. |
| [dyed_color](src/companion/component/types/DyedColorComponent.h) | Нативный цвет поддерживающих окраску моделей; непрозрачный RGB. |
| [enchantable](src/companion/component/types/EnchantableComponent.h) | Зачаровываемость стака при нативном подборе чар; категории и совместимость остаются Bedrock. |
| [enchantments](src/companion/component/types/EnchantmentsComponent.h) | Нативный список `ench`, включая книги; только реализованные в Bedrock чары. |
| [entity_data](src/companion/component/types/EntityDataComponent.h) | Bedrock NBT создаваемой сущности; выбор типа у яиц, сохранение сгенерированной идентичности. |
| [firework_explosion](src/companion/component/types/FireworkExplosionComponent.h) | Эффект звезды фейерверка; RGB переводится в ближайший цвет палитры Bedrock. |
| [fireworks](src/companion/component/types/FireworksComponent.h) | Длительность полёта ракеты и список взрывов через native NBT. |
| [food](src/companion/component/types/FoodComponent.h) | Питательность и абсолютные очки насыщения; действие употребления задаётся отдельно. |
| [instrument](src/companion/component/types/InstrumentComponent.h) | Звук, длительность и описание козьего рога; другие предметы получают только описание. |
| [interact_animation](src/companion/component/types/InteractAnimationComponent.h) | Взмах взаимодействия `whack`, `stab` или `none`, длительность в тиках и выбранная рука. |
| [item_model](src/companion/component/types/ItemModelComponent.h) | Модель зарегистрированного предмета Bedrock без замены его игровых свойств. |
| [jukebox_playable](src/companion/component/types/JukeboxPlayableComponent.h) | Одна из 22 нативных композиций проигрывателя; сохраняется исходный предмет. |
| [kinetic_weapon](src/companion/component/types/KineticWeaponComponent.h) | Кинетическая атака основной рукой через штатную систему Bedrock. |
| [lock](src/companion/component/types/LockComponent.h) | Условие для ключа в основной руке при открытии существующего контейнера. |
| [lodestone_tracker](src/companion/component/types/LodestoneTrackerComponent.h) | Цель компаса и серверная проверка магнетита без загрузки чанков. |

## Проверка зачаровываемости, урона и имени сущности

`enchantable.value` задаёт зачаровываемость для стола зачарований, а не ID чар.
Значение `30` не разрешает накладывать «Тягун» на меч через `/enchant`;
совместимость предмета и зачарования остаётся штатной.
Большее значение повышает шансы получить более сильные или дополнительные
совместимые чары за столом, но не гарантирует конкретные чары и не задаёт их уровень.

`damage_resistant` защищает выброшенный предмет и прочность экипировки от выбранного
типа урона. Компонент предмета не переносится на установленный блок: для проверки
огнестойкости доски нужно выбросить в огонь. `damage_type` меняет причину прямого
удара, сохраняя атакующего; причина `minecraft:campfire` сама по себе не поджигает цель.

Наглядная проверка `damage_type` — обычная свинья с огнестойкостью:

```mcfunction
/summon pig ~ ~ ~
/effect @e[type=pig,r=6,c=1] fire_resistance 120 0 true
/give @s diamond_sword[damage_type="minecraft:fire"]
/give @s diamond_sword
```

Удары мечом с огненной причиной не должны уменьшать здоровье этой свиньи, пока
действует огнестойкость. Обычный меч должен наносить урон. Ударять нужно напрямую,
основной рукой; компонент не меняет урон стрел или других косвенных источников.

В `entity_data` имя и его видимость задаются отдельными полями Bedrock:

```mcfunction
/give @s armor_stand[entity_data={id:"minecraft:armor_stand",CustomName:"Component probe",CustomNameVisible:1b}]
```

## `minecraft:kinetic_weapon` — адаптация Bedrock

Компонент включает штатную кинетическую атаку основной рукой. `delay_ticks`,
`damage_conditions`, `knockback_conditions`, `dismount_conditions` и
`damage_multiplier` передаются нативной системе Bedrock. Отсутствующее условие
отключает соответствующий эффект; дальность, погрешность луча и базовый модификатор
существующего кинетического оружия сохраняются. Для остальных предметов используются
штатные значения схемы Bedrock. `forward_movement` управляет выдвижением модели.
Обычные действия предмета имеют приоритет; offhand не запускает атаку основной рукой.

`sound` и `hit_sound` необязательны. Ресурсные имена воспроизводятся с серверной
проверкой радиуса. Контекстные события Bedrock сохраняют идентификатор и возраст
сущности: при указанном `range` клиент мода получает штатный звуковой пакет внутри
отдельного сообщения и применяет радиус к выбранному игрой звуку. Глобальные
определения звуков не меняются. Клиенты без поддержки этого канала получают штатный
пакет с обычным затуханием Bedrock; сервер всё равно ограничивает круг получателей.

Пример:
```mcfunction
/give @s amethyst_shard[kinetic_weapon={delay_ticks:20,damage_conditions:{max_duration_ticks:120},knockback_conditions:{max_duration_ticks:80},dismount_conditions:{max_duration_ticks:40},sound:"item.spear.use",hit_sound:"block.amethyst_block.hit"}]
```

Сигнатуры кинетической системы проверены для клиента и BDS 26.51.1. Сервер использует
общие start/contact хуки, а обновление клиентских флагов подключено только на клиенте.
Поведение в запущенной игре ещё требует проверки; успешная сборка и стенды с
подстановками SDK её не заменяют.

## `minecraft:custom_model_data` — доступ из ресурс-пака

Значения компонента доступны в нативных Molang-контроллерах, которым Bedrock передаёт
рендеримый предмет. Мод не выбирает произвольный предмет из руки игрока, если такого
контекста нет. Java JSON-модели автоматически не загружаются.

| Molang | Значение при отсутствии индекса |
|---|---|
| `query.mycompanion_model_float(index[, fallback])` | `0` |
| `query.mycompanion_model_flag(index[, fallback])` | `0` |
| `query.mycompanion_model_string(index[, fallback])` | пустая строка |
| `query.mycompanion_model_color(index[, fallback])` | `16777215` (белый RGB) |

Функции `query.mycompanion_model_has_float/flag/string/color(index)` возвращают `1`,
если соответствующий индекс присутствует, иначе `0`. Индекс — целое неотрицательное
число. Цвет возвращается как точно представимый RGB integer; строки сравниваются
с обычными строковыми литералами Molang. Например, условие
`query.mycompanion_model_string(0) == 'small'` может выбирать геометрию, а
`query.mycompanion_model_float(0, 4)` — элемент массива текстур.

`flags` сохраняются как NBT byte array, `colors` — как NBT int array. RGB-фракции
преобразуются с усечением: `[0.5,0,1]` даёт `0x7F00FF`.

## `minecraft:item_model` — визуальная модель Bedrock

Идентификатор выбирает модель зарегистрированного в Bedrock предмета, например:
`/give @s netherite_sword[item_model="minecraft:diamond_sword"]`.
Namespace по умолчанию — `minecraft`. Используются нативные геометрия, текстуры и
специальные ветки рендера выбранного предмета; Java JSON-модели не загружаются.
Неизвестное имя заменяется моделью `minecraft:info_update`.

Подмена применяется к GUI, рукам, головному слоту, выброшенным предметам, рамкам и
полкам. Предмет сохраняет исходные игровые свойства, количество, NBT и сетевой ID;
визуальная копия получает его компоненты, включая `profile` и `custom_model_data`.
Установка блока использует исходный предмет. Иконки и вспомогательные поля GUI
передаются через штатный DTO с восстановлением NBT только на стеке рендера.

SDK-сборка и стенды с подставными границами не заменяют проверку этих путей в игре.

## `minecraft:lock` — ключ контейнера

Компонент задаёт условие для предмета в основной руке игрока:

```mcfunction
/give @s chest[lock={components:{"minecraft:item_model":"minecraft:diamond"}}]
/give @s furnace[lock={components:{"minecraft:custom_name":"Furnace Key"}}]
/give @s barrel[lock={items:["minecraft:oak_planks","minecraft:diamond"],count:6,predicates:{custom_data:{bar:foo}}}]
```

`items` принимает Bedrock ID, список ID или один `#`-тег предметов Bedrock.
`count` — точное количество либо `{min:...,max:...}` с включёнными границами.
`components` сравнивает нормализованные значения поддерживаемых компонентов;
для имени, лора, повреждения, цвета и зачарований проверяется текущее нативное
состояние. Для `container` учитываются текущие слоты и полные данные вложенных
предметов, для `container_loot` — текущие таблица и seed. Это работает и для
предметов, полученных из BlockActor без исходного служебного описания компонента.
Обычная модель алмаза также соответствует `item_model="minecraft:diamond"`.
`predicates.custom_data` проверяет частичное совпадение NBT; остальные Java
подпредикаты отклоняются. Типы числовых NBT-тегов при таком сравнении различаются.

Замок хранится в данных существующего BlockActor контейнера. При открытии двойного
сундука требуется выполнить условия обеих половин. Неподходящий ключ вызывает
сообщение в actionbar и звук только у этого игрока. Проверка действует и в Creative;
наблюдатели пропускаются. Разрушение блока и автоматический перенос предметов
сохраняют штатное поведение Bedrock. Новые BlockActor не создаются.

Сохранение мира и штатная выдача предмета с NBT переносят замок; обычное разрушение
сундука не превращается в выдачу сундука со всем его содержимым. Данные замка из
клиентского пакета изменения BlockActor не могут заменить серверное значение.
Игровая проверка открытия, повторного входа и переноса контейнеров ещё требуется.

## Структура кода

- `component/types/<Name>Component.h/.cpp` — отдельный класс данных, кодек,
  применение/снятие и типизированный доступ; регистрация в `ComponentRegistry::registerBuiltins()`.
- `component/behavior/<Name>/` — механика компонента и принадлежащие ему хуки.
- `integration/` — один хук на общий метод, явная передача контекста и порядок
  вызова обработчиков компонентов. Сами механики остаются в `behavior`.
- `patch/<Name>/` — бинарные изменения; `interop/` — восстановленные типы SDK.
- `runtime/RuntimeManager` — ручная инициализация модулей и обратный откат.
  Экспортированные методы используют `LL_AUTO_*_HOOK`, адреса по сигнатурам —
  `LL_STATIC_HOOK` с явными `hook()`/`unhook()`.

Общий код расположен в `src/companion`, клиентский повторяет структуру под
`src-client/companion`, серверные точки платформы — в `src-server/companion`.

## Сборка клиента

В корне проекта последовательно выполнить команды из [AGENTS.md](AGENTS.md):

```powershell
xmake f -a x64 -m release -p windows -v -y --target_type=client
xmake project -v -k compile_commands -y
xmake -v -y
```

Результат: `build/windows/x64/release/MyCompanion.dll`. Параметры языка:
`c++20` и `_HAS_CXX23=1`. Пути SDK и инструментов анализа указаны в `AGENTS.md`.

## Лицензия

[MIT](LICENSE) © 2026 LordBombardir.
