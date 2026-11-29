[![English](https://custom-icon-badges.demolab.com/badge/-English-gray?style=for-the-badge)](COMPONENTS.md) [![Russian](https://custom-icon-badges.demolab.com/badge/-Russian-green?style=for-the-badge)](COMPONENTS.ru.md)

# MyCompanion component reference

This reference covers all 40 MyCompanion components for Minecraft Bedrock 26.51.1: their behavior, accepted values, and usage.

## Contents

- [Command format](#command-format)
- [Shared formats: text, color, sound, and effects](#shared-formats)
- Appearance: [custom_name](#custom_name), [item_name](#item_name), [lore](#lore), [rarity](#rarity), [enchantment_glint_override](#enchantment_glint_override), [tooltip_display](#tooltip_display).
- Durability and enchanting: [max_stack_size](#max_stack_size), [max_damage](#max_damage), [damage](#damage), [unbreakable](#unbreakable), [repair_cost](#repair_cost), [enchantable](#enchantable), [enchantments](#enchantments).
- Item use: [use_cooldown](#use_cooldown), [food](#food), [consumable](#consumable), [death_protection](#death_protection), [interact_animation](#interact_animation), [kinetic_weapon](#kinetic_weapon), [instrument](#instrument), [jukebox_playable](#jukebox_playable).
- Equipment and visuals: [equippable](#equippable), [glider](#glider), [profile](#profile), [item_model](#item_model), [custom_model_data](#custom_model_data), [dye](#dye), [dyed_color](#dyed_color).
- World interactions and data: [compostable](#compostable), [cooking_fuel](#cooking_fuel), [container](#container), [container_loot](#container_loot), [lock](#lock), [entity_data](#entity_data), [custom_data](#custom_data), [lodestone_tracker](#lodestone_tracker), [damage_resistant](#damage_resistant), [damage_type](#damage_type), [firework_explosion](#firework_explosion), [fireworks](#fireworks).

## Command format

```mcfunction
/give @s item[component=value,another_component=value] count
```

Components use SNBT: strings are `"text"`, compounds are `{field:value}`, and lists are `[value,value]`. Boolean values are `true` and `false`. Fractional numbers can be written as `1.5f`; the `f` explicitly selects the float type. An integer array is written as `[I;1,64,3]`.

The `minecraft:` component prefix is optional. Examples below use short names. The default item count is one. A Bedrock data value follows the count: for example, `skull ... 1 3` gives one player head.

```mcfunction
/give @s diamond[rarity=rare,max_stack_size=80] 70
/give @s diamond[minecraft:rarity=rare]
/replaceitem entity @s slot.hotbar 0 diamond[rarity=epic] 1
```

Use `!component` to remove a property from the item being created. This does not change an item already in your inventory. Use `/replaceitem` to replace an existing item.

```mcfunction
/give @s diamond_sword[!enchantments]
```

Components apply to an individual item or stack. Placement behavior is documented separately: arbitrary item properties do not automatically carry over to ordinary blocks.

Time in **ticks** uses 20 ticks = 1 second. Numeric fields accept finite values only. Required parameters are marked as required; other parameters may be omitted.

## Shared formats

### Text

Names, lore lines, and descriptions accept a string, a text compound, or a list of text components:

```snbt
"Wanderer's Blade"
{text:"Wanderer's Blade",color:"gold",bold:true,italic:false}
[{text:"Key to ",color:"gray"},{text:"the treasury",color:"yellow"}]
```

Supported fields are `text`, `extra`, `color`, `bold`, `italic`, and `obfuscated`. Named colors are `black`, `dark_blue`, `dark_green`, `dark_aqua`, `dark_red`, `dark_purple`, `gold`, `gray`, `dark_gray`, `blue`, `green`, `aqua`, `red`, `light_purple`, `yellow`, and `white`. A `#RRGGBB` color is matched to the nearest Bedrock palette color.

Translated instrument descriptions support `translate`, the `with` argument list, and `fallback` text. Translation keys come from Bedrock or a resource pack. Underlining, strikethrough, hover events, and click events are not supported in item names.

### Color

Specify RGB as an integer such as `65280`, or as channel fractions such as `[0.0f,1.0f,0.0f]`. Both examples are green. Channel fractions range from `0` to `1`; conversion to `0..255` channels truncates the fractional part. When ARGB is supplied, alpha is ignored.

### Sound

A sound event accepts a string or a compound:

```snbt
"random.orb"
{sound_id:"random.orb",range:24.0f}
```

`sound_id` is required in a compound. Optional `range` is a non-negative radius in blocks; `0` silences the sound. Without it, the event uses its normal range. The sound must exist in Bedrock or an enabled resource pack.

### Consumption and death protection effects

`consumable.on_consume_effects` and `death_protection.death_effects` accept an ordered list of compounds. Each requires `type`; the `minecraft:` prefix is optional.

| `type` | Parameters and behavior |
|---|---|
| `apply_effects` | Required `effects` list of status effect descriptions. `probability` is the chance to apply the list, from `0` to `1`, default `1`. |
| `remove_effects` | Required `effects`: one effect ID or a list of IDs to remove. |
| `clear_all_effects` | Removes all status effects; no additional fields. |
| `teleport_randomly` | Teleports to a safe location using chorus fruit rules. `diameter` is the search diameter in blocks, from `0` to `2147483520`, default `16`. |
| `play_sound` | Plays the required `sound` in the format above. |

A status effect in `apply_effects.effects` has these fields:

| Field | Value |
|---|---|
| `id` | Required Bedrock status effect ID, such as `speed` or `minecraft:regeneration`. |
| `duration` | Duration in ticks: `0..2147483647`; `-1` means infinite. Default `0`. |
| `amplifier` | Amplifier from `0` to `255`, default `0`. Value `0` means level I. |
| `ambient` | Whether this is an ambient effect, default `false`. |
| `show_particles` | Whether to show particles, default `true`. |
| `show_icon` | Bedrock's effect screen-display flag. Defaults to the value of `show_particles`. |

```snbt
[{type:"apply_effects",probability:1.0f,effects:[{id:"speed",duration:200,amplifier:1}]},
 {type:"remove_effects",effects:["poison","wither"]},
 {type:"play_sound",sound:"random.orb"}]
```

Java effect registry tags, `hidden_effect` chains, and `directional_particles` are not supported.

## Item appearance

### custom_name

Sets a custom name using the [text format](#text). Custom names are italic by default and can be changed on an anvil. A custom name takes precedence over `item_name`.

```mcfunction
/give @s diamond_sword[custom_name={text:"Wanderer's Blade",color:"gold",italic:false}]
```

### item_name

Sets the base item name using the [text format](#text). It is not italic by default. Anvil renaming adds a custom name above it while preserving the base name.

```mcfunction
/give @s stick[item_name={text:"Magic Wand",color:"light_purple"}]
```

### lore

Adds a description below the name. The value is a list of up to **256 lines**, each using the [text format](#text).

```mcfunction
/give @s diamond[lore=[{text:"A reward for your journey"},{text:"Not for sale",color:"red",italic:false}]]
```

### rarity

Sets rarity and the name color: `common` is white, `uncommon` is yellow, `rare` is aqua, and `epic` is light purple. Explicit text formatting can supply its own colors.

```mcfunction
/give @s stick[rarity=epic]
```

### enchantment_glint_override

A boolean: `true` enables enchantment glint; `false` hides it. This controls appearance; enchantments are configured separately.

```mcfunction
/give @s diamond[enchantment_glint_override=true]
/give @s diamond_sword[enchantments={sharpness:3},enchantment_glint_override=false]
```

### tooltip_display

Controls the hover tooltip in inventories and containers.

| Field | Value |
|---|---|
| `hide_tooltip` | `true` hides the entire tooltip. Default `false`. |
| `hidden_components` | A list of tooltip sections to hide. Default `[]`. The `minecraft:` prefix is optional. |

Available sections:

| ID | Hidden content |
|---|---|
| `lore` | Custom description. |
| `enchantments` | Enchantment names and levels on equipment. |
| `stored_enchantments` | Enchantments on an enchanted book. |
| `attribute_modifiers` | Displayed attack damage, armor, tool efficiency, and other item stats. |
| `trim` | Armor trim patterns and materials. |
| `dyed_color` | The dyed-item notice. |
| `potion_contents` | Potion and arrow effects, strength, and duration. |
| `suspicious_stew_effects` | Suspicious stew effects when the game allows them to be shown. |
| `ominous_bottle_amplifier` | The Bad Omen level on an ominous bottle. |
| `firework_explosion` | Firework star shape, colors, and effects. |
| `fireworks` | Rocket flight and explosions. |
| `jukebox_playable` | Song title and artist. |
| `instrument` | Goat horn variant or description. |
| `written_book_content` | Book author and copy generation. |
| `banner_patterns` | Banner and shield patterns. |
| `pot_decorations` | Decorated pot decorations. |
| `map_id` | Map scale, lock status, and other map information. |
| `container` | The shulker box contents summary. |
| `bundle_contents` | Bundle contents and weight, including the graphical preview. |
| `sulfur_cube_content` | Stored-block information on a bucket containing a sulfur cube. |
| `can_break` | Allowed blocks for breaking in Adventure mode. |
| `can_place_on` | Allowed placement surfaces in Adventure mode. |
| `item_lock` | Notices about restrictions on dropping or moving the item. |
| `keep_on_death` | The notice that the item is kept after death. |

These are display selectors: listing `trim` here does not mean the mod adds a component for assigning armor trims. Unknown IDs are preserved but do not hide anything. `unbreakable` has no separate hideable section. The item name and arbitrary add-on descriptions cannot be filtered individually.

```mcfunction
/give @s diamond_sword[enchantments={sharpness:3},tooltip_display={hidden_components:["enchantments"]}]
/give @s diamond[tooltip_display={hide_tooltip:true}]
```

## Durability and enchanting

### max_stack_size

An integer from **1 to 99**: the maximum number of items in one stack.

```mcfunction
/give @s diamond[max_stack_size=80] 70
/give @s golden_apple[max_stack_size=1]
```

### max_damage

An integer from **1 to 32767**: maximum durability. Which actions consume durability depends on the item type.

```mcfunction
/give @s wooden_pickaxe[max_damage=500]
```

### damage

An integer from **0 to 32767**: durability already lost. `0` means undamaged; remaining durability is the difference between the maximum and the damage value. This is not attack damage.

```mcfunction
/give @s diamond_sword[max_damage=1000,damage=250]
```

### unbreakable

An empty compound `{}`. The item retains durability during use, when worn while taking damage, and while gliding.

```mcfunction
/give @s elytra[unbreakable={}]
```

### repair_cost

An integer from **0 to 2147483647**: the anvil prior-work penalty in experience levels. This adds to the operation cost; `0` resets the penalty.

```mcfunction
/give @s diamond_sword[repair_cost=0]
```

### enchantable

A compound with required `value`: an integer from **1 to 2147483647**. Sets enchantability for enchanting-table offers and random enchanting.

A higher value affects the selection of stronger and additional enchantments. It is not an enchantment ID, a level, or a guaranteed result. Available enchantments, item compatibility, experience requirements, and lapis costs follow Bedrock rules.

```mcfunction
/give @s diamond_sword[enchantable={value:30}]
```

### enchantments

A compound in the form `{ID:level}`. IDs are Bedrock enchantment names with an optional `minecraft:` prefix; levels range from **0 to 255**, where `0` omits the enchantment. The value replaces the entire enchantment list. An empty compound `{}` removes enchantments and allows subsequent enchanting-table use.

Bedrock enchantments, including `lunge`, are supported. `binding_curse` and `vanishing_curse` also accept the aliases `binding` and `vanishing`. Java-only enchantments such as `sweeping_edge` are unavailable. Enchanted books retain Bedrock's normal stored-enchantment behavior.

Complete ID list:

- Protection: `protection`, `fire_protection`, `feather_falling`, `blast_protection`, `projectile_protection`, `thorns`, `respiration`, `depth_strider`, `aqua_affinity`, `frost_walker`, `soul_speed`, `swift_sneak`.
- Melee: `sharpness`, `smite`, `bane_of_arthropods`, `knockback`, `fire_aspect`, `looting`, `wind_burst`, `density`, `breach`, `lunge`.
- Tools: `efficiency`, `silk_touch`, `fortune`.
- Ranged weapons: `power`, `punch`, `flame`, `infinity`, `multishot`, `piercing`, `quick_charge`.
- Trident: `impaling`, `riptide`, `loyalty`, `channeling`.
- Fishing: `luck_of_the_sea`, `lure`.
- Durability and curses: `unbreaking`, `mending`, `binding_curse`, `vanishing_curse`.

```mcfunction
/give @s iron_sword[enchantments={sharpness:3,knockback:2}]
/give @s enchanted_book[enchantments={mending:1}]
```

## Item use

### use_cooldown

After successful use, prevents the item from being used again for a specified duration.

| Field | Value |
|---|---|
| `seconds` | Required positive number of seconds. |
| `cooldown_group` | A string group ID. Defaults to the item type ID. |

Items in the same group share a timer **per player**. The item being used sets the duration. Different groups have independent timers; an omitted namespace in a group means `minecraft:`.

```mcfunction
/give @s ender_pearl[use_cooldown={seconds:16.0f}] 2
/give @s ender_pearl[use_cooldown={seconds:16,cooldown_group:"companion:throwables"}] 2
/give @s snowball[use_cooldown={seconds:5,cooldown_group:"companion:throwables"}] 2
```

For the last two commands, throwing the pearl blocks both items for 16 seconds; throwing a snowball blocks both for 5 seconds.

### food

Changes an item's food statistics.

| Field | Value |
|---|---|
| `nutrition` | Required integer **0..2147483647**: restored hunger points. Two points equal one food icon. |
| `saturation` | Required number: saturation restored in absolute points. |
| `can_always_eat` | Allows eating at full hunger; default `false`. |

On existing food, this changes its nutritional value. Add `consumable` to make another item edible. Attribute limits, ordinary food effects, and container remainders follow Bedrock rules. Feeding entities retains their food eligibility, taming, and breeding rules.

```mcfunction
/give @s apple[food={nutrition:6,saturation:4,can_always_eat:true}]
/give @s gold_ingot[food={nutrition:6,saturation:4},consumable={}]
```

### consumable

Configures consumption: timing, animation, sound, and completion effects.

| Field | Default | Value |
|---|---|---|
| `consume_seconds` | `1.6` | Non-negative seconds; `0` means instant consumption. |
| `animation` | `eat` | `none`, `eat`, `drink`, `block`, `bow`, `spear`, `crossbow`, `spyglass`, `toot_horn`, `brush`, `bundle`, `trident`. |
| `sound` | Eating sound | A [sound event](#sound). |
| `has_consume_particles` | `true` | Whether to show consumption particles. |
| `on_consume_effects` | `[]` | An [effect list](#consumption-and-death-protection-effects). |

Time is converted to ticks by rounding down and must fit within **2147483647 ticks**. `trident` uses the spear animation; `bundle` displays as `none`. Choosing an animation alone does not add shield blocking or bow shooting.

Block placement and the item's ordinary interactions take priority. For example, adding this to a block item does not cancel placement. Configure food statistics separately with `food`.

```mcfunction
/give @s gold_ingot[consumable={consume_seconds:2,on_consume_effects:[{type:"clear_all_effects"}]}] 3
/give @s emerald[consumable={animation:drink,on_consume_effects:[{type:"apply_effects",effects:[{id:"speed",duration:200,amplifier:1}]}]}]
```

### death_protection

On otherwise lethal damage, consumes one held item and leaves its owner with **one health point**, or half a heart. If both hands contain a suitable item, the offhand is checked first. Activation uses the totem animation and sound.

Optional `death_effects` is an [effect list](#consumption-and-death-protection-effects), default `[]`. It replaces the ordinary totem effects: an empty list saves the owner without granting regeneration or other buffs. Void and `self_destruct` damage bypass protection according to Bedrock rules.

```mcfunction
/give @s nether_star[death_protection={death_effects:[{type:"clear_all_effects"}]}] 2
/give @s emerald[death_protection={},equippable={slot:offhand}]
```

### interact_animation

Changes the hand swing for building, interacting, using, and throwing items. Applies to either hand; mining and attack animations remain unchanged.

| Field | Value |
|---|---|
| `type` | `whack`, `stab`, or `none`. Default `whack`. |
| `duration` | Integer **1..2147483647** ticks, default `6`. |

Haste and Mining Fatigue modify the duration using game rules. For other players to see the selected hand, type, and duration, the mod is required on both the server and the observing client.

```mcfunction
/give @s oak_planks[interact_animation={type:stab,duration:10}] 16
/give @s snowball[interact_animation={type:none}] 16
```

### kinetic_weapon

Adds a main-hand kinetic attack. Its result depends on use duration, movement speed, and the target's relative speed.

| Field | Default | Value |
|---|---|---|
| `delay_ticks` | `0` | Delay of **0..65535** ticks. |
| `damage_conditions` | None | Conditions for dealing damage. |
| `knockback_conditions` | None | Conditions for knockback. |
| `dismount_conditions` | None | Conditions for dismounting the target. |
| `forward_movement` | `0` | A number controlling model extension during use. |
| `damage_multiplier` | `1` | Numeric damage multiplier. |
| `sound`, `hit_sound` | None | [Sounds](#sound) for use and impact. |

Each condition compound requires `max_duration_ticks`, from **0 to 32767** ticks. Optional `min_speed` and `min_relative_speed` set speed thresholds and default to `0`. Omitting a condition disables its effect. Range, hit tolerance, and repeated contacts follow Bedrock rules; `contact_cooldown_ticks` is not supported.

The item's ordinary action retains priority. An additional `use_cooldown` begins after a successful release; canceling use does not start the timer.

```mcfunction
/give @s amethyst_shard[kinetic_weapon={delay_ticks:20,damage_conditions:{max_duration_ticks:120},knockback_conditions:{max_duration_ticks:80},dismount_conditions:{max_duration_ticks:40},damage_multiplier:1.5f}]
```

### instrument

Changes the sound, use duration, and description of a **goat horn**. On other items, only the description is added.

A string selects a built-in horn: `ponder_goat_horn`, `sing_goat_horn`, `seek_goat_horn`, `feel_goat_horn`, `admire_goat_horn`, `call_goat_horn`, `yearn_goat_horn`, or `dream_goat_horn`. The `minecraft:` prefix is optional.

A custom definition is a compound with four required fields:

| Field | Value |
|---|---|
| `sound_event` | A [sound event](#sound). |
| `use_duration` | Non-negative seconds; converted ticks are rounded down and must not exceed **2147483647**. |
| `range` | Positive sound radius in blocks. Explicit `sound_event.range` takes precedence. |
| `description` | [Text](#text) displayed in the tooltip. |

Use duration does not change the horn's normal 140-tick cooldown. Add `use_cooldown` to configure a timer. Java's `durability_damage` parameter is not supported.

```mcfunction
/give @s goat_horn[instrument="feel_goat_horn"]
/give @s goat_horn[instrument={sound_event:"random.orb",use_duration:2,range:30,description:"Signal Horn"}]
```

### jukebox_playable

Allows the item to be inserted into a jukebox to play a selected song. Ejecting it returns the original item with its components.

The value is one string ID: `13`, `cat`, `blocks`, `chirp`, `far`, `mall`, `mellohi`, `stal`, `strad`, `ward`, `11`, `wait`, `pigstep`, `otherside`, `5`, `relic`, `creator`, `creator_music_box`, `precipice`, `tears`, `lava_chicken`, or `bounce`. Numeric IDs must also be **quoted**. The `minecraft:` prefix is optional.

The corresponding Bedrock music disc supplies the duration and comparator signal. Custom Java song definitions are unavailable.

```mcfunction
/give @s diamond[jukebox_playable="pigstep"]
/give @s emerald[jukebox_playable="13"]
```

## Equipment and visuals

### equippable

Allows an item to be equipped in a selected slot.

| Field | Default | Value |
|---|---|---|
| `slot` | Required | `head`, `chest`, `legs`, `feet`, `body`, `mainhand`, `offhand`, `saddle`. |
| `equip_sound` | `armor.equip_generic` | Equip [sound](#sound). |
| `allowed_entities` | All entities | One ID or a list of IDs/families, such as `minecraft:horse`, `player`, or `#undead`. |
| `dispensable` | `true` | Allow equipping by a dispenser. |
| `swappable` | `true` | Allow right-click equipping and swapping, respecting Curse of Binding. |
| `damage_on_hurt` | `true` | Lose durability when the wearer takes damage. |
| `equip_on_interact` | `false` | Equip on an entity or armor stand during interaction. |
| `can_be_sheared` | `false` | Allow removal from an entity with shears, dropping the item. |
| `shearing_sound` | `item.shears.snip` | [Sound](#sound) played when sheared off. |

`offhand` allows the item in the offhand slot. `saddle` uses an existing saddle slot on an eligible entity. `asset_id` and `camera_overlay` are preserved but do not change the equipment model or screen overlay: these Java features are not supported.

```mcfunction
/give @s emerald[equippable={slot:offhand}]
/give @s emerald[equippable={slot:saddle,allowed_entities:["minecraft:horse","minecraft:donkey"],equip_on_interact:true}]
/give @s glass[equippable={slot:head,equip_sound:"block.glass.break"}]
```

### glider

An empty compound `{}`. Enables gliding when the item is equipped in the appropriate armor slot. The chest slot is used by default; use `equippable.slot` to select another slot.

Gliding consumes one durability point every 20 ticks if the item has durability and is not `unbreakable`.

```mcfunction
/give @s leather_chestplate[glider={}]
/give @s stick[glider={},equippable={slot:chest},max_damage=500]
```

### profile

Sets the appearance of a player head. Give a `skull` item with data value `3` to obtain a player head. Supports head geometry, the outer layer, and animated skin details, including Character Creator skins.

The value can be a player name string or a compound:

| Field | Value |
|---|---|
| `name` | Player name, up to 16 printable ASCII characters with no whitespace. |
| `id` | Player UUID: a string, a four-integer array `[I;…]`, or a four-integer list. |
| `sync` | Follow appearance updates. Default `true`. |
| `model` | `wide` or `slim`; both use the skin's head geometry. |
| `properties` | A list of `{name:"textures",value:"…",signature:"…"}` properties. `value` is a Base64 texture description; `signature` is optional. |

For ordinary use, `name` or `id` is sufficient. The server looks up the skin in its local database of known players. A standard head is shown if the appearance is not yet known. Data is stored in the server mod's `data/players/` directory and sent to clients for rendering; clients keep received data only for the session.

`sync:false` captures the appearance known to the server when the component is applied, including geometry and animations. If no skin is cached at that point, there is nothing to capture and the head keeps its standard appearance.

A non-empty `properties` list selects a fixed texture and takes precedence over name/UUID lookup; an empty list is ignored. Texture identifiers are resolved only through the server's local database. There are no downloads from Mojang or other external URLs. The `texture`, `cape`, and `elytra` fields do not load resource-pack images or change head appearance.

For manually supplied `properties`, `value` contains Base64-encoded JSON in this form:

```json
{"textures":{"SKIN":{"url":"texture identifier from the server database"}}}
```

An arbitrary URL without a matching database entry cannot supply a new skin. Use a name or UUID for ordinary head creation; manually preparing a texture property is unnecessary.

```mcfunction
/give @s skull[profile="LordBombardir"] 1 3
/give @s skull[profile={name:"LordBombardir",sync:false}] 1 3
/give @s skull[profile={id:[I;306070887,-820361344,-1837812196,739287108]}] 1 3
```

### item_model

A string Bedrock item ID whose model is used for rendering. An omitted namespace means `minecraft:`. An unknown ID displays the missing-content block.

Changes appearance in inventories, hands, the head slot, item frames, shelves, and dropped items. Gameplay properties belong to the original item: an iron sword with a diamond sword model retains iron sword properties. Block placement also uses the original item.

```mcfunction
/give @s iron_sword[item_model="minecraft:diamond_sword"]
```

### custom_model_data

Passes values to a Bedrock resource pack for selecting model variants, textures, or colors. All fields are optional and default to `[]`:

| Field | List elements |
|---|---|
| `floats` | Finite numbers. |
| `flags` | `true`/`false`; also accepts a byte array `[B;…]` containing `0` and `1`. |
| `strings` | Strings. |
| `colors` | [RGB colors](#color); also accepts an integer array `[I;…]`. |

Without a resource pack that reads these values, adding data does not change the model. Java JSON models are not loaded.

```mcfunction
/give @s wooden_sword[custom_model_data={floats:[2.0f],flags:[true],strings:["probe"],colors:[65280]}]
```

Resource packs read the values through Molang. Indices start at `0`:

| Query | Result when the value is missing |
|---|---|
| `query.mycompanion_model_float(index[, fallback])` | `0` or the supplied `fallback`. |
| `query.mycompanion_model_flag(index[, fallback])` | `0` or `fallback`; an existing flag returns `0`/`1`. |
| `query.mycompanion_model_string(index[, fallback])` | An empty string or `fallback`; strings compare using Molang rules. |
| `query.mycompanion_model_color(index[, fallback])` | White RGB `16777215` or `fallback`. |
| `query.mycompanion_model_has_float(index)` | `1` if the element exists, otherwise `0`. |
| `query.mycompanion_model_has_flag(index)` | The same for `flags`. |
| `query.mycompanion_model_has_string(index)` | The same for `strings`. |
| `query.mycompanion_model_has_color(index)` | The same for `colors`. |

For example, a resource-pack variant selection condition:

```molang
query.mycompanion_model_has_float(0) && query.mycompanion_model_float(0) == 2.0
```

### dye

Sets the color an item supplies when used **as a dye**. The value is one string: `white`, `orange`, `magenta`, `light_blue`, `yellow`, `lime`, `pink`, `gray`, `light_gray`, `cyan`, `purple`, `blue`, `brown`, `green`, `red`, or `black`.

The color applies to supported loom, cauldron, banner, firework, sign, and entity dye interactions. Armor is dyed through cauldrons using Bedrock rules. The item keeps its appearance; recipes requiring a specific item ID still match that ID.

```mcfunction
/give @s emerald[dye="red"] 8
```

### dyed_color

Sets an item's [RGB color](#color) when its model supports tinting: leather armor, leather horse armor, and compatible add-on items. Adding this component does not tint a model that lacks tint support.

```mcfunction
/give @s leather_helmet[dyed_color=65280]
/give @s leather_chestplate[dyed_color=[0.5f,1.0f,0.2f]]
```

## World interactions and data

### compostable

Allows the item to be used in a composter. Required `layers` accepts a number of layers or a built-in rule ID.

A number is rounded to the nearest integer; negative values become `0`, with a maximum of `7`. The item is consumed even when the result is zero. Constant values do not get a guaranteed first layer.

| `layers` rule | Chance to add one layer |
|---|---|
| `minecraft:compostable/always_add_one` | 100% |
| `minecraft:compostable/low` | 30% |
| `minecraft:compostable/low_medium` | 50% |
| `minecraft:compostable/medium` | 65% |
| `minecraft:compostable/medium_high` | 85% |

Probabilistic rules guarantee the first layer. The `minecraft:` prefix is optional. Other Java providers are unavailable. Automation supports hoppers, hopper minecarts, droppers, and crafters; dispensers act normally and farmers retain their seed selection rules.

```mcfunction
/give @s diamond[compostable={layers:3}] 4
/give @s cobblestone[compostable={layers:"minecraft:compostable/low"}]
```

### cooking_fuel

Makes an item fuel and sets cooking speed.

| Field | Value |
|---|---|
| `burn_time` | Required burn ticks or rule ID. Rounded to a whole number; non-positive values do not consume fuel. Maximum **2147483520**. |
| `speed_multiplier` | Required numeric speed multiplier or rule ID. A non-positive number is treated as `1`. |

Base cooking duration is 200 ticks. The result is `ceil(200 / speed_multiplier)`, with a minimum of one tick and a maximum of **2147483647 ticks**. A positive multiplier too small to fit that duration is rejected. Constant values act identically in furnaces, smokers, and blast furnaces.

Built-in time rules use the `minecraft:cooking/` prefix:

| Rule name | Ticks in a regular furnace |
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

For `time_*` rules, burn duration is halved in smokers and blast furnaces. Additional rules with the same prefix are `normal_burn_time_reduction_factor` and `normal_speed_multiplier`, which return `1`; `fast_burn_time_reduction_factor` and `fast_speed_multiplier`, which return `2`; and `speed_default`, which selects `1` for regular furnaces and `2` for fast furnaces. Other providers are unsupported.

```mcfunction
/give @s cobblestone[cooking_fuel={burn_time:400,speed_multiplier:2}] 4
/give @s cobblestone[cooking_fuel={burn_time:"minecraft:cooking/time_coal",speed_multiplier:"minecraft:cooking/speed_default"}]
```

### container

Sets container contents using a list of `{slot:…,item:{…}}` entries. Supports up to **256 entries** with unique slots `0..255`.

| Entry field | Value |
|---|---|
| `slot` | Required slot number, starting at `0`. |
| `item.id` | Required existing Bedrock item ID. |
| `item.count` | Count, default `1`; must fit the item's allowed stack size. |
| `item.data` | Bedrock data value **0..32767**, default `0`. |
| `item.components` | A compound of components for the nested item, including property removals. |

Contents are loaded when a supported container is placed. Its capacity stays unchanged: extra entries do not enlarge a chest or furnace. Nested items are limited to 16 levels. On an item that does not create a container, the description remains item data only.

```mcfunction
/give @s barrel[container=[{slot:0,item:{id:apple,count:3}},{slot:1,item:{id:diamond,components:{custom_data:{key:7}}}}]]
/give @s shulker_box[container=[{slot:0,item:{id:diamond_sword,components:{enchantments:{sharpness:3}}}}]]
```

### container_loot

Assigns a loot table to a container. The game generates loot when the placed container is opened, provided it supports loot tables.

| Field | Value |
|---|---|
| `loot_table` | Required loot-table path or ID from enabled Bedrock behavior packs. |
| `seed` | Integer **−2147483648..2147483647**, default `0` for normal random seeding. |

`chests/desert_pyramid` and `minecraft:chests/desert_pyramid` both select `loot_tables/chests/desert_pyramid.json`. Another namespace becomes a directory under `loot_tables`. Java tables and 64-bit seeds outside this range are unsupported.

```mcfunction
/give @s chest[container_loot={loot_table:"chests/desert_pyramid",seed:17}]
```

### lock

Sets conditions for a key the player must hold in the **main hand** to open the placed container. All supplied conditions must match together; omitted fields impose no restriction.

| Field | Value |
|---|---|
| `items` | One item ID, a list of up to 1024 IDs, or one Bedrock item `#` tag. |
| `count` | An exact non-negative count, or `{min:…,max:…}` with inclusive bounds. Either bound may be omitted; maximum **2147483647**. |
| `components` | A compound of exact supported component values required on the key. |
| `predicates.custom_data` | Partial matching of custom NBT data: the key may have extra fields. |

Value types matter: `7` and the byte `7b` differ in partial NBT matching. Names, lore, durability, enchantments, color, and contents are checked against the key's current state. Other Java sub-predicates are unavailable. Nested predicates are limited to 16 levels; partial NBT matching is limited to 64 levels and 65536 comparisons.

Both halves of a double chest are checked. Locks apply in Creative; spectators bypass them. Breaking blocks and automated transfers retain normal behavior. A lock does not protect contents from hoppers or destruction.

```mcfunction
/give @s chest[lock={predicates:{custom_data:{key:7}}}]
/give @s emerald[custom_data={key:7},custom_name:"Treasury Key"]
```

Place the chest, hold the emerald in your main hand, and open it. Another example requires a particular key type and count:

```mcfunction
/give @s barrel[lock={items:["minecraft:emerald"],count:{min:3}}]
```

### entity_data

Sets data on the entity created by an item. The compound requires a string entity `id` and accepts additional **Bedrock entity NBT** fields. The `minecraft:` prefix is optional.

For spawn eggs, `id` selects the entity. Other items must create an entity of the matching type. Displaying a name requires both `CustomName` and `CustomNameVisible:1b`. The game preserves the spawned entity's identity and passenger links. Java fields are not automatically translated into Bedrock fields.

Item frames and other items represented as blocks in Bedrock do not receive entity data through this component.

```mcfunction
/give @s armor_stand[entity_data={id:"minecraft:armor_stand",CustomName:"Guard",CustomNameVisible:1b}]
```

### custom_data

An arbitrary NBT compound for custom tags and conditions. Also accepts an SNBT string containing a compound. Data does not replace built-in item properties; names and durability have their own components. A tag has no gameplay effect by itself but can be checked by components such as `lock`.

```mcfunction
/give @s iron_sword[custom_data={owner:"Alex",quest:{id:7}}]
/give @s emerald[custom_data='{key:7,quest:{stage:2}}']
```

### lodestone_tracker

Sets a target for a compass or lodestone compass. Other items retain the data without gaining a compass needle.

| Field | Value |
|---|---|
| `target` | Target compound. Without it, the needle spins. |
| `target.pos` | Required within the target: an array `[I;x,y,z]` or a list of three integer coordinates **−2147483648..2147483647**. |
| `target.dimension` | Required within the target: a dimension ID such as `overworld`, `nether`, or `the_end`. The `minecraft:` prefix is optional. |
| `tracked` | Check whether a lodestone exists; default `true`. |

With `tracked:true`, a missing lodestone at a loaded target removes the component. Checks run once per second for compasses in player inventories and equipment; unloaded chunks are not loaded for checking. With `tracked:false`, any point can be selected. A target in another dimension makes the needle spin. Using the compass on a lodestone updates the target and enables tracking.

```mcfunction
/give @s compass[lodestone_tracker={target:{pos:[I;0,64,0],dimension:"overworld"},tracked:false}]
/give @s compass[lodestone_tracker={}]
```

### damage_resistant

Protects **dropped items** and worn armor durability from selected damage. Required `types` is one string group:

| Group | Damage |
|---|---|
| `#minecraft:is_fire` | Fire. |
| `#minecraft:is_explosion` | Explosions. |
| `#minecraft:is_projectile` | Projectiles. |
| `#minecraft:is_fall` | Falling. |
| `#minecraft:is_drowning` | Drowning. |
| `#minecraft:is_freezing` | Freezing. |
| `#minecraft:is_lightning` | Lightning. |

Use `#bedrock:<cause>` for a single Bedrock cause, such as `#bedrock:magic`. Other Java groups are not accepted. This does not protect the wearer's health or ordinary tool durability lost through use. Placed blocks do not receive this protection.

```mcfunction
/give @s oak_planks[damage_resistant={types:"#minecraft:is_fire"}]
```

To test this, drop the planks into fire while keeping them as an item entity.

### damage_type

A string Bedrock damage-cause ID, such as `entity_attack`, `projectile`, `fire`, `fire_tick`, `lava`, `campfire`, `magic`, or `freezing`. The `minecraft:` prefix is optional.

Changes the cause of a **direct main-hand attack**, preserving damage amount and attacker. Armor processing, immunity, and death messages follow Bedrock rules for that cause. Arrows, other separate projectiles, and thorns are unaffected. A fire cause does not set the target on fire by itself.

```mcfunction
/give @s diamond_sword[damage_type="minecraft:fire"]
```

To test this, give a pig Fire Resistance and compare attacks using an ordinary sword and the modified sword.

```mcfunction
/summon pig ~ ~ ~
/effect @e[type=pig,r=6,c=1] fire_resistance 120 0 true
```

### firework_explosion

Configures a firework star. Adding this data to an arbitrary item does not turn it into a star.

| Field | Default | Value |
|---|---|---|
| `shape` | `small_ball` | `small_ball`, `large_ball`, `star`, `creeper`, `burst`. |
| `colors` | `[]` | A list of explosion [RGB colors](#color). |
| `fade_colors` | `[]` | A list of fade colors. |
| `has_trail` | `false` | Add a trail. |
| `has_twinkle` | `false` | Add twinkling. |

Colors are matched to the nearest of Bedrock's 16 firework palette colors. To see the explosion, craft a rocket with the star or put its description in `fireworks.explosions`.

```mcfunction
/give @s firework_star[firework_explosion={shape:star,colors:[16711680],fade_colors:[16776960],has_trail:true,has_twinkle:true}]
```

### fireworks

Configures a firework rocket. Its normal launch methods and elytra boosting remain available.

| Field | Value |
|---|---|
| `flight_duration` | Integer **0..127**, default `1`. A flight-duration parameter, not seconds. |
| `explosions` | Up to **256** descriptions in the [firework_explosion](#firework_explosion) format, default `[]`. |

Negative durations are not supported. On another item type, the data does not add rocket launching.

```mcfunction
/give @s firework_rocket[fireworks={flight_duration:2,explosions:[{shape:creeper,colors:[65280],has_trail:true}]}] 8
```
