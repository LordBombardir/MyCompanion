[![Английский](https://custom-icon-badges.demolab.com/badge/-Английский-green?style=for-the-badge)](COMPONENTS.md) [![Русский](https://custom-icon-badges.demolab.com/badge/-Русский-gray?style=for-the-badge)](COMPONENTS.ru.md)

# Справочник компонентов MyCompanion

Здесь описаны все 40 компонентов MyCompanion для Minecraft Bedrock 26.51.1: что они меняют, какие значения принимают и как ими пользоваться.

## Содержание

- [Формат команд](#формат-команд)
- [Общие форматы: текст, цвет, звук и эффекты](#общие-форматы)
- Оформление: [custom_name](#custom_name), [item_name](#item_name), [lore](#lore), [rarity](#rarity), [enchantment_glint_override](#enchantment_glint_override), [tooltip_display](#tooltip_display).
- Прочность и зачарования: [max_stack_size](#max_stack_size), [max_damage](#max_damage), [damage](#damage), [unbreakable](#unbreakable), [repair_cost](#repair_cost), [enchantable](#enchantable), [enchantments](#enchantments).
- Использование: [use_cooldown](#use_cooldown), [food](#food), [consumable](#consumable), [death_protection](#death_protection), [interact_animation](#interact_animation), [kinetic_weapon](#kinetic_weapon), [instrument](#instrument), [jukebox_playable](#jukebox_playable).
- Экипировка и внешний вид: [equippable](#equippable), [glider](#glider), [profile](#profile), [item_model](#item_model), [custom_model_data](#custom_model_data), [dye](#dye), [dyed_color](#dyed_color).
- Мир и данные: [compostable](#compostable), [cooking_fuel](#cooking_fuel), [container](#container), [container_loot](#container_loot), [lock](#lock), [entity_data](#entity_data), [custom_data](#custom_data), [lodestone_tracker](#lodestone_tracker), [damage_resistant](#damage_resistant), [damage_type](#damage_type), [firework_explosion](#firework_explosion), [fireworks](#fireworks).

## Формат команд

```mcfunction
/give @s предмет[компонент=значение,другой_компонент=значение] количество
```

Компоненты записываются в формате SNBT: строки — `"текст"`, объекты — `{поле:значение}`, списки — `[значение,значение]`. Логические значения — `true` и `false`. Дробные числа можно записывать как `1.5f`; `f` явно указывает тип float. Целочисленный массив записывается как `[I;1,64,3]`.

Префикс `minecraft:` в имени компонента необязателен. Все примеры ниже используют короткую запись. Количество по умолчанию — один предмет. Bedrock data value указывается после количества: например, `skull ... 1 3` — одна голова игрока.

```mcfunction
/give @s diamond[rarity=rare,max_stack_size=80] 70
/give @s diamond[minecraft:rarity=rare]
/replaceitem entity @s slot.hotbar 0 diamond[rarity=epic] 1
```

Запись `!компонент` удаляет свойство с создаваемого предмета. Она не изменяет предмет, уже лежащий в инвентаре. Для замены существующего предмета используй `/replaceitem`.

```mcfunction
/give @s diamond_sword[!enchantments]
```

Компоненты применяются к конкретному предмету или стаку. Их действие при установке блока описано отдельно: произвольные свойства предмета не переносятся на обычные блоки автоматически.

Время в **тиках** считается из расчёта 20 тиков = 1 секунда. Поля, обозначенные как числа, принимают только конечные значения. Если параметр обязателен, он отмечен словом «обязателен»; остальные можно пропускать.

## Общие форматы

### Текст

Имена, строки лора и описания принимают строку, текстовый объект или список текстовых компонентов:

```snbt
"Клинок странника"
{text:"Клинок странника",color:"gold",bold:true,italic:false}
[{text:"Ключ ",color:"gray"},{text:"сокровищницы",color:"yellow"}]
```

Поддерживаются `text`, `extra`, `color`, `bold`, `italic` и `obfuscated`. Именованные цвета: `black`, `dark_blue`, `dark_green`, `dark_aqua`, `dark_red`, `dark_purple`, `gold`, `gray`, `dark_gray`, `blue`, `green`, `aqua`, `red`, `light_purple`, `yellow`, `white`. Цвет вида `#RRGGBB` подбирается к ближайшему цвету палитры Bedrock.

Для переводимых описаний инструментов доступны `translate`, список аргументов `with` и запасной текст `fallback`; ключи перевода берутся из Bedrock или ресурс-пака. Подчёркивание, зачёркивание, события наведения и нажатия в названиях предметов не поддерживаются.

### Цвет

RGB можно указать целым числом `65280` или списком долей каналов `[0.0f,1.0f,0.0f]`. Оба примера означают зелёный. Доли каналов находятся в диапазоне `0..1`; при переводе в каналы `0..255` дробная часть отбрасывается. Если передан ARGB, прозрачность игнорируется.

### Звук

Звуковое событие задаётся строкой либо объектом:

```snbt
"random.orb"
{sound_id:"random.orb",range:24.0f}
```

`sound_id` обязателен в объекте. Необязательный `range` — неотрицательный радиус в блоках; `0` отключает звук. Без него используется обычная дальность события. Нужен звук, существующий в Bedrock или подключённом ресурс-паке.

### Эффекты употребления и защиты от смерти

`consumable.on_consume_effects` и `death_protection.death_effects` принимают упорядоченный список объектов. У каждого обязателен `type`; префикс `minecraft:` можно опускать.

| `type` | Параметры и действие |
|---|---|
| `apply_effects` | Обязательный список `effects` с описаниями эффектов. `probability` — вероятность применения списка от `0` до `1`, по умолчанию `1`. |
| `remove_effects` | Обязательное `effects`: ID эффекта или список ID, которые нужно снять. |
| `clear_all_effects` | Снимает все статусные эффекты; дополнительных полей нет. |
| `teleport_randomly` | Телепортирует в безопасное место по правилам плода хоруса. `diameter` — диаметр поиска от `0` до `2147483520` блоков, по умолчанию `16`. |
| `play_sound` | Воспроизводит обязательный `sound` в формате выше. |

Описание одного эффекта в `apply_effects.effects`:

| Поле | Значение |
|---|---|
| `id` | Обязательный ID статусного эффекта Bedrock, например `speed` или `minecraft:regeneration`. |
| `duration` | Длительность в тиках: `0..2147483647`; `-1` — бесконечно. По умолчанию `0`. |
| `amplifier` | Усилитель `0..255`, по умолчанию `0`. Значение `0` означает первый уровень. |
| `ambient` | Признак фонового эффекта, по умолчанию `false`. |
| `show_particles` | Показывать частицы, по умолчанию `true`. |
| `show_icon` | Флаг экранного отображения эффекта Bedrock. По умолчанию совпадает с `show_particles`. |

```snbt
[{type:"apply_effects",probability:1.0f,effects:[{id:"speed",duration:200,amplifier:1}]},
 {type:"remove_effects",effects:["poison","wither"]},
 {type:"play_sound",sound:"random.orb"}]
```

Теги реестров эффектов Java, цепочки `hidden_effect` и параметр `directional_particles` не поддерживаются.

## Оформление предметов

### custom_name

Задаёт пользовательское имя. Значение — [текст](#текст). Такое имя по умолчанию выделяется курсивом; его можно изменить на наковальне. Пользовательское имя имеет приоритет над `item_name`.

```mcfunction
/give @s diamond_sword[custom_name={text:"Клинок странника",color:"gold",italic:false}]
```

### item_name

Задаёт базовое имя предмета в формате [текста](#текст). По умолчанию оно без курсива. Переименование на наковальне задаёт пользовательское имя поверх него, сохраняя базовое.

```mcfunction
/give @s stick[item_name={text:"Волшебная палочка",color:"light_purple"}]
```

### lore

Добавляет описание под именем. Значение — список до **256 строк**, каждая из которых использует [текстовый формат](#текст).

```mcfunction
/give @s diamond[lore=[{text:"Награда за путешествие"},{text:"Не для продажи",color:"red",italic:false}]]
```

### rarity

Меняет редкость и цвет имени: `common` — белый, `uncommon` — жёлтый, `rare` — голубой, `epic` — светло-фиолетовый. Явное оформление текстового имени может задавать собственные цвета.

```mcfunction
/give @s stick[rarity=epic]
```

### enchantment_glint_override

Логическое значение: `true` включает блеск зачарования, `false` скрывает его. Влияет на внешний вид; сами зачарования задаются отдельно.

```mcfunction
/give @s diamond[enchantment_glint_override=true]
/give @s diamond_sword[enchantments={sharpness:3},enchantment_glint_override=false]
```

### tooltip_display

Управляет всплывающей подсказкой в инвентаре и контейнерах.

| Поле | Значение |
|---|---|
| `hide_tooltip` | `true` скрывает всю подсказку. По умолчанию `false`. |
| `hidden_components` | Список разделов подсказки, которые нужно скрыть. По умолчанию `[]`. Префикс `minecraft:` необязателен. |

Доступные разделы:

| ID | Что скрывается |
|---|---|
| `lore` | Пользовательское описание. |
| `enchantments` | Названия и уровни чар на экипировке. |
| `stored_enchantments` | Чары на зачарованной книге. |
| `attribute_modifiers` | Сведения об уроне, броне, эффективности инструмента и других отображаемых характеристиках. |
| `trim` | Узоры и материалы отделки брони. |
| `dyed_color` | Отметка об окрашенном предмете. |
| `potion_contents` | Эффекты, сила и длительность зелий и стрел. |
| `suspicious_stew_effects` | Эффекты подозрительного супа, когда игра разрешает их показывать. |
| `ominous_bottle_amplifier` | Уровень «Дурного знамения» у зловещей бутылочки. |
| `firework_explosion` | Форма, цвета и особенности звезды фейерверка. |
| `fireworks` | Полёт и взрывы ракеты. |
| `jukebox_playable` | Название композиции и исполнитель. |
| `instrument` | Вариант звука козьего рога или его описание. |
| `written_book_content` | Автор и поколение копии книги. |
| `banner_patterns` | Узоры знамён и щитов. |
| `pot_decorations` | Украшения узорчатого горшка. |
| `map_id` | Масштаб, состояние блокировки и другие сведения карты. |
| `container` | Краткое содержимое шалкерового ящика. |
| `bundle_contents` | Содержимое и вес мешка, включая графическое превью. |
| `sulfur_cube_content` | Сведения о блоке внутри ведра с серным кубом. |
| `can_break` | Список разрешённых для разрушения блоков в Adventure. |
| `can_place_on` | Список блоков, на которые можно ставить предмет в Adventure. |
| `item_lock` | Сообщения о запрете выбрасывания или перемещения предмета. |
| `keep_on_death` | Сообщение о сохранении предмета после смерти. |

Это селекторы отображения: например, `trim` в этом списке не означает, что мод добавляет компонент для выдачи отделки. Неизвестные ID сохраняются, но ничего не скрывают. У `unbreakable` отдельного скрываемого раздела нет. Имя предмета и произвольные описания из дополнений отдельно не фильтруются.

```mcfunction
/give @s diamond_sword[enchantments={sharpness:3},tooltip_display={hidden_components:["enchantments"]}]
/give @s diamond[tooltip_display={hide_tooltip:true}]
```

## Прочность и зачарования

### max_stack_size

Целое число **1..99** — максимальное количество предметов в одном стаке.

```mcfunction
/give @s diamond[max_stack_size=80] 70
/give @s golden_apple[max_stack_size=1]
```

### max_damage

Целое число **1..32767** — максимальная прочность. Действия, расходующие прочность, определяются видом предмета.

```mcfunction
/give @s wooden_pickaxe[max_damage=500]
```

### damage

Целое число **0..32767** — уже потраченная прочность. `0` означает новый предмет; оставшаяся прочность определяется разницей между максимумом и повреждением. Это не урон, наносимый при атаке.

```mcfunction
/give @s diamond_sword[max_damage=1000,damage=250]
```

### unbreakable

Пустой объект `{}`. Предмет сохраняет прочность при использовании, получении урона в экипировке и полёте.

```mcfunction
/give @s elytra[unbreakable={}]
```

### repair_cost

Целое число **0..2147483647** — штраф за предыдущие работы на наковальне в уровнях опыта. Это добавка к стоимости операции; `0` сбрасывает штраф.

```mcfunction
/give @s diamond_sword[repair_cost=0]
```

### enchantable

Объект с обязательным полем `value`: целое число **1..2147483647**. Задаёт зачаровываемость при выборе чар столом зачарований и случайном зачаровании.

Большее значение влияет на подбор более сильных и дополнительных чар. Это не ID зачарования, не его уровень и не гарантия результата. Доступные чары, их совместимость с предметом, требования опыта и лазурита определяются Bedrock.

```mcfunction
/give @s diamond_sword[enchantable={value:30}]
```

### enchantments

Объект вида `{ID:уровень}`. ID — имя зачарования Bedrock с необязательным `minecraft:`; уровень — **0..255**, где `0` исключает зачарование. Значение заменяет список чар целиком. Пустой объект `{}` убирает чары и оставляет возможность зачаровать предмет за столом.

Поддерживаются чары Bedrock, включая `lunge`; `binding_curse`/`vanishing_curse` принимаются также как `binding`/`vanishing`. Java-only чары вроде `sweeping_edge` недоступны. На зачарованных книгах используется обычное для Bedrock поведение хранения чар.

Полный список ID:

- Защита: `protection`, `fire_protection`, `feather_falling`, `blast_protection`, `projectile_protection`, `thorns`, `respiration`, `depth_strider`, `aqua_affinity`, `frost_walker`, `soul_speed`, `swift_sneak`.
- Ближний бой: `sharpness`, `smite`, `bane_of_arthropods`, `knockback`, `fire_aspect`, `looting`, `wind_burst`, `density`, `breach`, `lunge`.
- Инструменты: `efficiency`, `silk_touch`, `fortune`.
- Стрельба: `power`, `punch`, `flame`, `infinity`, `multishot`, `piercing`, `quick_charge`.
- Трезубец: `impaling`, `riptide`, `loyalty`, `channeling`.
- Рыбалка: `luck_of_the_sea`, `lure`.
- Прочность и проклятия: `unbreaking`, `mending`, `binding_curse`, `vanishing_curse`.

```mcfunction
/give @s iron_sword[enchantments={sharpness:3,knockback:2}]
/give @s enchanted_book[enchantments={mending:1}]
```

## Использование предметов

### use_cooldown

После успешного использования блокирует повторное применение предмета на заданное время.

| Поле | Значение |
|---|---|
| `seconds` | Обязательное положительное число секунд. |
| `cooldown_group` | Строковый ID группы. По умолчанию используется ID вида предмета. |

Предметы одной группы разделяют таймер **для каждого игрока отдельно**. Продолжительность задаёт использованный предмет. У разных групп таймеры независимы; пропущенный namespace в группе означает `minecraft:`.

```mcfunction
/give @s ender_pearl[use_cooldown={seconds:16.0f}] 2
/give @s ender_pearl[use_cooldown={seconds:16,cooldown_group:"companion:throwables"}] 2
/give @s snowball[use_cooldown={seconds:5,cooldown_group:"companion:throwables"}] 2
```

В последних двух командах бросок жемчуга блокирует и снежки на 16 секунд; бросок снежка — оба предмета на 5 секунд.

### food

Меняет пищевую ценность предмета.

| Поле | Значение |
|---|---|
| `nutrition` | Обязательное целое число **0..2147483647**: восстановленные очки голода. Два очка — один значок еды. |
| `saturation` | Обязательное число: восстановленное насыщение в абсолютных очках. |
| `can_always_eat` | Разрешает есть при полном голоде; по умолчанию `false`. |

На обычной еде компонент меняет её пищевую ценность. Чтобы съесть другой предмет, добавь `consumable`. Пределы шкал, обычные эффекты еды и возврат тары определяются Bedrock. При кормлении существ сохраняются их правила приёма пищи, приручения и размножения.

```mcfunction
/give @s apple[food={nutrition:6,saturation:4,can_always_eat:true}]
/give @s gold_ingot[food={nutrition:6,saturation:4},consumable={}]
```

### consumable

Задаёт употребление предмета: время, анимацию, звук и эффекты после завершения.

| Поле | По умолчанию | Значение |
|---|---|---|
| `consume_seconds` | `1.6` | Неотрицательное число секунд; `0` — мгновенно. |
| `animation` | `eat` | `none`, `eat`, `drink`, `block`, `bow`, `spear`, `crossbow`, `spyglass`, `toot_horn`, `brush`, `bundle`, `trident`. |
| `sound` | Звук еды | [Звуковое событие](#звук). |
| `has_consume_particles` | `true` | Показывать частицы употребления. |
| `on_consume_effects` | `[]` | [Список эффектов](#эффекты-употребления-и-защиты-от-смерти). |

Время переводится в тики с округлением вниз и должно помещаться в **2147483647 тиков**. `trident` использует анимацию копья; `bundle` отображается как `none`. Выбор анимации сам по себе не добавляет блокирование щитом или выстрел из лука.

Установка блока и обычное взаимодействие предмета имеют приоритет. Например, компонент на блоке не отменяет его установку. Показатели еды задаются отдельным `food`.

```mcfunction
/give @s gold_ingot[consumable={consume_seconds:2,on_consume_effects:[{type:"clear_all_effects"}]}] 3
/give @s emerald[consumable={animation:drink,on_consume_effects:[{type:"apply_effects",effects:[{id:"speed",duration:200,amplifier:1}]}]}]
```

### death_protection

При смертельном уроне расходует один предмет в руке и оставляет владельцу **одно очко здоровья** — половину сердца. При наличии подходящего предмета в обеих руках первой проверяется вторая рука. Срабатывание сопровождается анимацией и звуком тотема.

`death_effects` — необязательный [список эффектов](#эффекты-употребления-и-защиты-от-смерти), по умолчанию `[]`. Он заменяет обычные эффекты тотема: пустой список спасает от смерти, но не даёт регенерацию и другие усиления. Урон пустоты и `self_destruct` обходит защиту по правилам Bedrock.

```mcfunction
/give @s nether_star[death_protection={death_effects:[{type:"clear_all_effects"}]}] 2
/give @s emerald[death_protection={},equippable={slot:offhand}]
```

### interact_animation

Меняет взмах руки при установке блоков, взаимодействии, использовании и броске предметов. Работает с обеими руками; анимации добычи и атаки остаются обычными.

| Поле | Значение |
|---|---|
| `type` | `whack`, `stab` или `none`. По умолчанию `whack`. |
| `duration` | Целое число **1..2147483647** тиков, по умолчанию `6`. |

Эффекты спешки и усталости меняют длительность по правилам игры. Для отображения выбранной руки, типа и длительности у других игроков мод нужен и серверу, и наблюдающему клиенту.

```mcfunction
/give @s oak_planks[interact_animation={type:stab,duration:10}] 16
/give @s snowball[interact_animation={type:none}] 16
```

### kinetic_weapon

Добавляет кинетическую атаку основной рукой. Результат зависит от длительности использования, скорости движения и относительной скорости цели.

| Поле | По умолчанию | Значение |
|---|---|---|
| `delay_ticks` | `0` | Задержка **0..65535** тиков. |
| `damage_conditions` | Нет | Условия нанесения урона. |
| `knockback_conditions` | Нет | Условия отбрасывания. |
| `dismount_conditions` | Нет | Условия сбивания с ездового существа. |
| `forward_movement` | `0` | Число, управляющее выдвижением модели при использовании. |
| `damage_multiplier` | `1` | Числовой множитель урона. |
| `sound`, `hit_sound` | Нет | [Звуки](#звук) использования и попадания. |

У каждого объекта условий обязательное `max_duration_ticks` — **0..32767** тиков. Необязательные `min_speed` и `min_relative_speed` задают пороги скорости и по умолчанию равны `0`. Отсутствие объекта отключает соответствующий эффект. Дальность, точность попадания и повторные контакты определяются Bedrock; `contact_cooldown_ticks` не поддерживается.

Обычное действие предмета сохраняет приоритет. Дополнительный `use_cooldown` запускается после успешного завершения использования; отмена не запускает таймер.

```mcfunction
/give @s amethyst_shard[kinetic_weapon={delay_ticks:20,damage_conditions:{max_duration_ticks:120},knockback_conditions:{max_duration_ticks:80},dismount_conditions:{max_duration_ticks:40},damage_multiplier:1.5f}]
```

### instrument

Меняет звук, время использования и описание **козьего рога**. На других предметах добавляется только описание.

Строковое значение выбирает один из рогов: `ponder_goat_horn`, `sing_goat_horn`, `seek_goat_horn`, `feel_goat_horn`, `admire_goat_horn`, `call_goat_horn`, `yearn_goat_horn`, `dream_goat_horn`. Префикс `minecraft:` необязателен.

Собственное описание задаётся объектом с четырьмя обязательными полями:

| Поле | Значение |
|---|---|
| `sound_event` | [Звуковое событие](#звук). |
| `use_duration` | Неотрицательное время в секундах; число тиков округляется вниз и не превышает **2147483647**. |
| `range` | Положительный радиус звука в блоках. Явный `sound_event.range` имеет приоритет над ним. |
| `description` | [Текст](#текст), показываемый в подсказке. |

Время использования не меняет обычный кулдаун рога в 140 тиков. Для своего таймера добавь `use_cooldown`. Java-параметр `durability_damage` не поддерживается.

```mcfunction
/give @s goat_horn[instrument="feel_goat_horn"]
/give @s goat_horn[instrument={sound_event:"random.orb",use_duration:2,range:30,description:"Сигнальный рог"}]
```

### jukebox_playable

Позволяет вставить предмет в проигрыватель и воспроизвести выбранную композицию. После извлечения возвращается исходный предмет с его компонентами.

Значение — строка с одним из ID: `13`, `cat`, `blocks`, `chirp`, `far`, `mall`, `mellohi`, `stal`, `strad`, `ward`, `11`, `wait`, `pigstep`, `otherside`, `5`, `relic`, `creator`, `creator_music_box`, `precipice`, `tears`, `lava_chicken`, `bounce`. Числовые ID тоже записываются **в кавычках**. Префикс `minecraft:` необязателен.

Используются длительность и сигнал компаратора соответствующей пластинки Bedrock. Собственные определения композиций Java недоступны.

```mcfunction
/give @s diamond[jukebox_playable="pigstep"]
/give @s emerald[jukebox_playable="13"]
```

## Экипировка и внешний вид

### equippable

Разрешает экипировать предмет в выбранный слот.

| Поле | По умолчанию | Значение |
|---|---|---|
| `slot` | Обязателен | `head`, `chest`, `legs`, `feet`, `body`, `mainhand`, `offhand`, `saddle`. |
| `equip_sound` | `armor.equip_generic` | [Звук](#звук) экипировки. |
| `allowed_entities` | Все существа | Один ID или список ID/семейств: `minecraft:horse`, `player`, `#undead` и т. п. |
| `dispensable` | `true` | Разрешить экипировку раздатчиком. |
| `swappable` | `true` | Разрешить надевание и замену по ПКМ с учётом проклятия несъёмности. |
| `damage_on_hurt` | `true` | Расходовать прочность при получении урона владельцем. |
| `equip_on_interact` | `false` | Надевать на существо или стойку при взаимодействии. |
| `can_be_sheared` | `false` | Разрешить снять предмет с существа ножницами с выпадением предмета. |
| `shearing_sound` | `item.shears.snip` | [Звук](#звук) снятия ножницами. |

`offhand` открывает возможность положить предмет во вторую руку. `saddle` использует существующий слот седла у подходящего существа. `asset_id` и `camera_overlay` сохраняются, но не меняют модель экипировки и экранный оверлей: эти возможности Java не поддерживаются.

```mcfunction
/give @s emerald[equippable={slot:offhand}]
/give @s emerald[equippable={slot:saddle,allowed_entities:["minecraft:horse","minecraft:donkey"],equip_on_interact:true}]
/give @s glass[equippable={slot:head,equip_sound:"block.glass.break"}]
```

### glider

Пустой объект `{}`. Даёт возможность планировать, когда предмет находится в подходящем слоте брони. По умолчанию используется грудной слот; другой задаётся через `equippable.slot`.

Полёт расходует единицу прочности каждые 20 тиков, если у предмета есть прочность и нет `unbreakable`.

```mcfunction
/give @s leather_chestplate[glider={}]
/give @s stick[glider={},equippable={slot:chest},max_damage=500]
```

### profile

Задаёт внешний вид головы игрока. Для получения головы используй предмет `skull` с data value `3`. Поддерживаются геометрия головы, второй слой и анимированные детали скина, включая скины редактора персонажа.

Можно передать имя строкой либо объект:

| Поле | Значение |
|---|---|
| `name` | Имя игрока длиной до 16 печатных ASCII-символов без пробелов. |
| `id` | UUID игрока: строка, массив из четырёх целых `[I;…]` или список из четырёх целых. |
| `sync` | Следовать изменениям внешнего вида игрока. По умолчанию `true`. |
| `model` | `wide` или `slim`; обе модели используют геометрию головы скина. |
| `properties` | Список свойств `{name:"textures",value:"…",signature:"…"}`. `value` — Base64-описание текстуры; `signature` необязательна. |

Для обычного использования достаточно `name` или `id`. Сервер берёт скин из локальной базы известных ему игроков. Если внешность ещё неизвестна серверу, отображается стандартная голова. Данные хранятся в серверной папке мода `data/players/` и передаются клиентам для отображения; клиент хранит полученное только на время сессии.

`sync:false` фиксирует известный серверу облик в момент применения компонента, включая геометрию и анимации. Если в этот момент скина нет в базе, фиксировать нечего — голова остаётся стандартной.

Непустой `properties` задаёт фиксированную текстуру и имеет приоритет над поиском по имени/UUID; пустой список игнорируется. Идентификаторы текстур разрешаются только через локальную базу сервера. Загрузки с Mojang и по другим внешним URL нет. Поля `texture`, `cape`, `elytra` не загружают изображения из ресурс-паков и на внешний вид головы не влияют.

Для ручного задания `properties` поле `value` содержит закодированный в Base64 JSON такого вида:

```json
{"textures":{"SKIN":{"url":"идентификатор текстуры из базы сервера"}}}
```

Произвольная ссылка без соответствующей записи в базе не даёт новый скин. Для обычной выдачи головы используй имя или UUID — готовить это свойство вручную не требуется.

```mcfunction
/give @s skull[profile="LordBombardir"] 1 3
/give @s skull[profile={name:"LordBombardir",sync:false}] 1 3
/give @s skull[profile={id:[I;306070887,-820361344,-1837812196,739287108]}] 1 3
```

### item_model

Строковый ID предмета Bedrock, чья модель используется для отображения. Пропущенный namespace означает `minecraft:`. Неизвестный ID отображается как блок неизвестного содержимого.

Меняет вид в инвентаре, руках, головном слоте, рамке, полке и у выброшенного предмета. Игровые свойства остаются у исходного предмета: например, железный меч с моделью алмазного сохраняет свойства железного. Установка блока также использует исходный предмет.

```mcfunction
/give @s iron_sword[item_model="minecraft:diamond_sword"]
```

### custom_model_data

Передаёт данные в ресурс-пак Bedrock для выбора вариантов модели, текстуры или цвета. Все поля необязательны и по умолчанию равны `[]`:

| Поле | Элементы списка |
|---|---|
| `floats` | Конечные числа. |
| `flags` | `true`/`false`; также принимается байтовый массив `[B;…]` из `0` и `1`. |
| `strings` | Строки. |
| `colors` | [RGB-цвета](#цвет); также принимается целочисленный массив `[I;…]`. |

Без использующего эти значения ресурс-пака добавление данных не меняет модель. Java JSON-модели не загружаются.

```mcfunction
/give @s wooden_sword[custom_model_data={floats:[2.0f],flags:[true],strings:["probe"],colors:[65280]}]
```

Ресурс-пак получает значения через Molang. Индексация начинается с `0`:

| Запрос | Результат при отсутствии значения |
|---|---|
| `query.mycompanion_model_float(index[, fallback])` | `0` или переданный `fallback`. |
| `query.mycompanion_model_flag(index[, fallback])` | `0` или `fallback`; существующий флаг возвращает `0`/`1`. |
| `query.mycompanion_model_string(index[, fallback])` | Пустая строка или `fallback`; строки сравниваются по правилам Molang. |
| `query.mycompanion_model_color(index[, fallback])` | Белый RGB `16777215` или `fallback`. |
| `query.mycompanion_model_has_float(index)` | `1`, если элемент существует, иначе `0`. |
| `query.mycompanion_model_has_flag(index)` | То же для `flags`. |
| `query.mycompanion_model_has_string(index)` | То же для `strings`. |
| `query.mycompanion_model_has_color(index)` | То же для `colors`. |

Например, условие выбора варианта в ресурс-паке:

```molang
query.mycompanion_model_has_float(0) && query.mycompanion_model_float(0) == 2.0
```

### dye

Задаёт цвет, который предмет даёт при использовании **как красителя**. Значение — одна из строк: `white`, `orange`, `magenta`, `light_blue`, `yellow`, `lime`, `pink`, `gray`, `light_gray`, `cyan`, `purple`, `blue`, `brown`, `green`, `red`, `black`.

Цвет применяется в поддерживаемых взаимодействиях с ткацким станком, котлом, знамёнами, фейерверками, табличками и окрашиваемыми существами. Окраска брони выполняется через котёл по правилам Bedrock. Сам предмет сохраняет свой вид; рецепты, требующие конкретный ID предмета, продолжают проверять этот ID.

```mcfunction
/give @s emerald[dye="red"] 8
```

### dyed_color

Задаёт [RGB-цвет](#цвет) предмета, модель которого поддерживает окраску: кожаной брони, кожаной конской брони и совместимых предметов дополнений. Модель без поддержки окраски от добавления компонента не перекрасится.

```mcfunction
/give @s leather_helmet[dyed_color=65280]
/give @s leather_chestplate[dyed_color=[0.5f,1.0f,0.2f]]
```

## Взаимодействие с миром и данные

### compostable

Разрешает использовать предмет в компостере. Обязательное поле `layers` принимает число слоёв либо ID встроенного правила.

Число округляется до ближайшего целого, отрицательные значения дают `0`, максимум — `7`. Предмет расходуется и при нулевом результате. Для постоянного значения гарантии первого слоя нет.

| Правило `layers` | Вероятность добавить один слой |
|---|---|
| `minecraft:compostable/always_add_one` | 100% |
| `minecraft:compostable/low` | 30% |
| `minecraft:compostable/low_medium` | 50% |
| `minecraft:compostable/medium` | 65% |
| `minecraft:compostable/medium_high` | 85% |

У вероятностных правил первый слой гарантирован. Префикс `minecraft:` можно опустить. Другие правила Java недоступны. Поддерживается автоматизация воронками, вагонетками с воронкой, выбрасывателями и сборщиками; раздатчик действует как обычно, фермеры сохраняют собственный выбор семян.

```mcfunction
/give @s diamond[compostable={layers:3}] 4
/give @s cobblestone[compostable={layers:"minecraft:compostable/low"}]
```

### cooking_fuel

Делает предмет топливом и задаёт скорость приготовления.

| Поле | Значение |
|---|---|
| `burn_time` | Обязательное число тиков горения или ID правила. Округляется до целого; неположительное значение не расходует топливо. Максимум **2147483520**. |
| `speed_multiplier` | Обязательный числовой множитель скорости или ID правила. Неположительное число считается равным `1`. |

Базовое приготовление занимает 200 тиков. Результат — `ceil(200 / speed_multiplier)`, минимум один тик и максимум **2147483647** тиков. Слишком малый положительный множитель, превышающий этот срок, отклоняется. Постоянные значения действуют одинаково в печи, коптильне и плавильной печи.

Встроенные правила времени имеют префикс `minecraft:cooking/`:

| Имя правила | Тики обычной печи |
|---|---|
| `time_bamboo` | 50 |
| `time_blaze_rod` | 2400 |
| `time_boats` | 1200 |
| `time_coal` | 1600 |
| `time_coal_block` | 16000 |
| `time_dried_kelp_block` | 4001 |
| `time_dry_plants` | 100 |
| `time_hanging_signs` | 800 |
| `time_lava_bucket` | 20000 |
| `time_roots`, `time_wood_blocks`, `time_wood_items_small` | 300 |
| `time_wood_items_extra_small` | 100 |
| `time_wood_items_large` | 200 |
| `time_wood_slabs` | 150 |
| `time_wool` | 100 |
| `time_wool_carpets` | 67 |
| `time_wool_slabs` | 50 |

У `time_*` длительность в коптильне и плавильной печи вдвое меньше. Дополнительно доступны правила с тем же префиксом: `normal_burn_time_reduction_factor` и `normal_speed_multiplier` возвращают `1`; `fast_burn_time_reduction_factor` и `fast_speed_multiplier` — `2`; `speed_default` выбирает `1` для печи и `2` для быстрых печей. Другие правила не поддерживаются.

```mcfunction
/give @s cobblestone[cooking_fuel={burn_time:400,speed_multiplier:2}] 4
/give @s cobblestone[cooking_fuel={burn_time:"minecraft:cooking/time_coal",speed_multiplier:"minecraft:cooking/speed_default"}]
```

### container

Задаёт содержимое контейнера списком записей `{slot:…,item:{…}}`. До **256 записей** с уникальными слотами `0..255`.

| Поле записи | Значение |
|---|---|
| `slot` | Обязательный номер слота, начиная с `0`. |
| `item.id` | Обязательный существующий ID предмета Bedrock. |
| `item.count` | Количество, по умолчанию `1`; должно помещаться в разрешённый этому предмету стак. |
| `item.data` | Bedrock data value **0..32767**, по умолчанию `0`. |
| `item.components` | Объект с компонентами вложенного предмета, включая удаление свойств. |

Содержимое загружается после установки поддерживаемого контейнера. Его вместимость остаётся обычной: лишние слоты не расширяют сундук или печь. Вложенные предметы допускаются до 16 уровней. На предмете, который не создаёт контейнер, данные остаются данными предмета.

```mcfunction
/give @s barrel[container=[{slot:0,item:{id:apple,count:3}},{slot:1,item:{id:diamond,components:{custom_data:{key:7}}}}]]
/give @s shulker_box[container=[{slot:0,item:{id:diamond_sword,components:{enchantments:{sharpness:3}}}}]]
```

### container_loot

Назначает таблицу добычи контейнеру. Добыча создаётся игрой при открытии установленного контейнера, поддерживающего таблицы.

| Поле | Значение |
|---|---|
| `loot_table` | Обязательный путь или ID таблицы из активных behavior packs Bedrock. |
| `seed` | Целое **−2147483648..2147483647**, по умолчанию `0` — обычный случайный выбор. |

`chests/desert_pyramid` и `minecraft:chests/desert_pyramid` означают `loot_tables/chests/desert_pyramid.json`. Другой namespace становится каталогом внутри `loot_tables`. Java-таблицы и 64-битные seed за указанными границами не поддерживаются.

```mcfunction
/give @s chest[container_loot={loot_table:"chests/desert_pyramid",seed:17}]
```

### lock

Задаёт условия для ключа, который игрок должен держать в **основной руке**, открывая установленный контейнер. Все заданные условия должны выполняться вместе; пропущенное поле не накладывает ограничений.

| Поле | Значение |
|---|---|
| `items` | Один ID предмета, список до 1024 ID или один `#`-тег предметов Bedrock. |
| `count` | Точное неотрицательное количество либо `{min:…,max:…}` с включёнными границами. Границы необязательны; максимум **2147483647**. |
| `components` | Объект с точными значениями поддерживаемых компонентов ключа. |
| `predicates.custom_data` | Частичное совпадение пользовательских NBT-данных: у ключа могут быть и другие поля. |

Типы значений имеют значение: число `7` и байт `7b` в частичном NBT-сравнении различаются. Для имён, лора, прочности, чар, цвета и содержимого учитывается текущее состояние ключа. Другие подпредикаты Java недоступны. Глубина вложенных предикатов — до 16, частичного NBT-сравнения — до 64, с пределом 65536 сравнений.

У двойного сундука проверяются обе половины. Замок действует и в Creative; наблюдатели обходят проверку. Разрушение и автоматический перенос предметов сохраняют обычное поведение. Замок не гарантирует защиту содержимого от воронок или разрушения.

```mcfunction
/give @s chest[lock={predicates:{custom_data:{key:7}}}]
/give @s emerald[custom_data={key:7},custom_name:"Ключ сокровищницы"]
```

Установи сундук, возьми изумруд в основную руку и открой его. Другой пример — требование конкретного вида ключа и количества:

```mcfunction
/give @s barrel[lock={items:["minecraft:emerald"],count:{min:3}}]
```

### entity_data

Задаёт данные сущности, создаваемой предметом. Объект содержит обязательный строковый `id` сущности и дополнительные поля **NBT Bedrock**. Префикс `minecraft:` можно опустить.

У яиц призыва `id` выбирает существо. Другой предмет должен создавать сущность соответствующего типа. Для отображения имени нужны и `CustomName`, и `CustomNameVisible:1b`. Идентичность создаваемой сущности и связи пассажиров сохраняются игрой. Java-поля автоматически не переводятся в Bedrock.

Рамки и другие предметы, представленные в Bedrock блоками, не получают через этот компонент данные сущности.

```mcfunction
/give @s armor_stand[entity_data={id:"minecraft:armor_stand",CustomName:"Страж",CustomNameVisible:1b}]
```

### custom_data

Произвольный объект NBT для собственных меток и условий. Также принимается SNBT-строка, содержащая объект. Данные не заменяют встроенные свойства предмета; имя или прочность задаются своими компонентами. Самостоятельного игрового действия у метки нет; её может проверять, например, `lock`.

```mcfunction
/give @s iron_sword[custom_data={owner:"Alex",quest:{id:7}}]
/give @s emerald[custom_data='{key:7,quest:{stage:2}}']
```

### lodestone_tracker

Задаёт цель компасу или компасу магнетита. На других предметах сохраняет данные без добавления стрелки.

| Поле | Значение |
|---|---|
| `target` | Объект цели. Без него стрелка вращается. |
| `target.pos` | Обязательный в цели массив `[I;x,y,z]` или список из трёх целых координат **−2147483648..2147483647**. |
| `target.dimension` | Обязательный в цели ID измерения, например `overworld`, `nether`, `the_end`. Префикс `minecraft:` необязателен. |
| `tracked` | Проверять наличие магнетита; по умолчанию `true`. |

При `tracked:true` отсутствие магнетита в загруженной цели снимает компонент. Проверка выполняется раз в секунду для компасов в инвентаре и экипировке игрока; незагруженные чанки не загружаются ради неё. При `tracked:false` можно указать произвольную точку. Цель в другом измерении вызывает вращение стрелки. Использование на магнетите заменяет цель и включает проверку.

```mcfunction
/give @s compass[lodestone_tracker={target:{pos:[I;0,64,0],dimension:"overworld"},tracked:false}]
/give @s compass[lodestone_tracker={}]
```

### damage_resistant

Защищает **выброшенный предмет** и прочность надетой брони от выбранного типа урона. Обязательное `types` — одна строка с группой:

| Группа | Урон |
|---|---|
| `#minecraft:is_fire` | Огненный. |
| `#minecraft:is_explosion` | Взрывы. |
| `#minecraft:is_projectile` | Снаряды. |
| `#minecraft:is_fall` | Падение. |
| `#minecraft:is_drowning` | Утопление. |
| `#minecraft:is_freezing` | Замерзание. |
| `#minecraft:is_lightning` | Молния. |

Для одной причины Bedrock доступна запись `#bedrock:<причина>`, например `#bedrock:magic`. Другие группы Java не принимаются. Здоровье владельца и обычный износ инструмента при работе компонент не защищает. Установленный блок также не получает эту защиту.

```mcfunction
/give @s oak_planks[damage_resistant={types:"#minecraft:is_fire"}]
```

Для проверки выброси доски в огонь, сохранив их в виде предмета.

### damage_type

Строковый ID причины урона Bedrock: например, `entity_attack`, `projectile`, `fire`, `fire_tick`, `lava`, `campfire`, `magic`, `freezing`. Префикс `minecraft:` необязателен.

Меняет причину **прямого удара основной рукой**, сохраняя величину урона и атакующего. Защита, иммунитет и сообщения о смерти определяются этой причиной по правилам Bedrock. Стрелы, другие отдельные снаряды и шипы компонент не изменяет. Огненная причина сама по себе не поджигает цель.

```mcfunction
/give @s diamond_sword[damage_type="minecraft:fire"]
```

Проверка: дай свинье огнестойкость и сравни удары обычным мечом и мечом с компонентом.

```mcfunction
/summon pig ~ ~ ~
/effect @e[type=pig,r=6,c=1] fire_resistance 120 0 true
```

### firework_explosion

Настраивает звезду фейерверка. Произвольный предмет от добавления этих данных звездой не становится.

| Поле | По умолчанию | Значение |
|---|---|---|
| `shape` | `small_ball` | `small_ball`, `large_ball`, `star`, `creeper`, `burst`. |
| `colors` | `[]` | Список [RGB-цветов](#цвет) взрыва. |
| `fade_colors` | `[]` | Список цветов затухания. |
| `has_trail` | `false` | Добавлять след. |
| `has_twinkle` | `false` | Добавлять мерцание. |

Цвета подбираются к ближайшему из 16 цветов фейерверков Bedrock. Чтобы увидеть взрыв, используй звезду при создании ракеты либо задай её описание в `fireworks.explosions`.

```mcfunction
/give @s firework_star[firework_explosion={shape:star,colors:[16711680],fade_colors:[16776960],has_trail:true,has_twinkle:true}]
```

### fireworks

Настраивает ракету фейерверка. Сохраняются её обычные способы запуска и ускорение элитр.

| Поле | Значение |
|---|---|
| `flight_duration` | Целое **0..127**, по умолчанию `1`. Параметр продолжительности полёта, а не секунды. |
| `explosions` | До **256** описаний в формате [firework_explosion](#firework_explosion), по умолчанию `[]`. |

Отрицательная длительность не поддерживается. На другом виде предмета данные не добавляют действие запуска ракеты.

```mcfunction
/give @s firework_rocket[fireworks={flight_duration:2,explosions:[{shape:creeper,colors:[65280],has_trail:true}]}] 8
```
