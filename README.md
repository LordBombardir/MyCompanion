[![English](https://custom-icon-badges.demolab.com/badge/-English-gray?style=for-the-badge)](README.md) [![Russian](https://custom-icon-badges.demolab.com/badge/-Russian-green?style=for-the-badge)](README.ru.md)

# MyCompanion

Java-style item components for Minecraft Bedrock.

MyCompanion lets you create items with custom properties using familiar game commands. Give a sword its own durability and name, allow an emerald in the offhand slot, or turn an ordinary item into food, fuel, or a music disc. Changes apply to the item you give: other items of the same type keep their usual properties.

Use it to build adventure maps, quest rewards, server items, and custom gameplay mechanics.

## Features

- **Item appearance:** names, lore, rarity, color, and enchantment glint.
- **Gameplay properties:** durability, stack size, enchantments, and use cooldowns.
- **New uses for items:** food, composting, fuel, instruments, equipment, and death protection.
- **Map and server tools:** prefilled containers, locks and keys, entity spawn data, and compass targets.
- **Models and animations:** item model overrides, resource-pack selection data, and player heads with their owners' skins.

There are **40 components**. See the [complete component reference](docs/COMPONENTS.md) for parameters, limitations, and commands, or the [developer API documentation](docs/API.md) to integrate with MyCompanion from C++ mods.

## Compatibility and installation

The current build targets **LeviLamina 26.60.10** on **Windows x64**, with **Minecraft Bedrock 26.60.5** for the client and **BDS 26.60.6** for the server.

1. Install [LeviLamina](https://github.com/LiteLDev/LeviLamina) for your game or server version.
2. Choose the MyCompanion build for the client (`client`) or BDS (`server`).
3. Extract the entire `MyCompanion` folder, including `MyCompanion.dll` and `manifest.json`:

   | Build | Installation directory |
   |---|---|
   | Client | `mods/MyCompanion/` inside the game version directory |
   | BDS | `plugins/MyCompanion/` inside the server directory |

4. Restart the game or server.

For multiplayer, install the mod on the server and players' clients: the client handles the added models, animations, and player head rendering. Commands require cheats in a local world or the appropriate server permissions.

## Usage

Place components in square brackets after the item ID. Separate components with commas:

```mcfunction
/give @s diamond_sword[custom_name="Wanderer's Blade",rarity=epic,max_damage=3000]
```

Place the item count after the closing bracket:

```mcfunction
/give @s diamond[max_stack_size=80] 70
```

The `minecraft:` component prefix is optional. The same format works in `/replaceitem`. Use `!component_name` to remove a property from the item being given:

```mcfunction
/give @s diamond_sword[!enchantments]
```

Operators can run `/data` to list the main-hand item's components and their values in chat. The listing includes current values such as enchantments and durability, plus native Bedrock stack settings such as item locks. Values are displayed as SNBT; some use Bedrock's native format.

## Try it out

**An offhand emerald** can be moved into the offhand slot:

```mcfunction
/give @s emerald[equippable={slot:offhand}]
```

**Edible gold** restores hunger and saturation after two seconds of consumption:

```mcfunction
/give @s gold_ingot[consumable={consume_seconds:2},food={nutrition:6,saturation:4}]
```

**A player head** uses the skin known to the server and follows its updates:

```mcfunction
/give @s skull[profile={name:"LordBombardir"}] 1 3
```

Add `sync:false` to keep the head's current appearance. Skins come from the server's local database; the mod does not contact Mojang or download images from external URLs.

**A reward chest** contains apples and a diamond after placement:

```mcfunction
/give @s chest[container=[{slot:0,item:{id:apple,count:3}},{slot:1,item:{id:diamond}}]]
```

## Before creating your own items

Item, entity, sound, and enchantment IDs follow Bedrock Edition. The [reference](docs/COMPONENTS.md) explains each component's behavior, including differences from Java Edition.

Item properties do not automatically carry over to placed blocks. For example, fire-resistant dropped planks do not make a fire-resistant building. Container contents, locks, and player heads persist after placement where supported by the corresponding component.

Custom visuals driven by `custom_model_data` require a Bedrock resource pack that reads those values. Adding the component alone does not create a model.

## Feedback

Report bugs or suggest components in [Issues](https://github.com/LordBombardir/MyCompanion/issues). For a bug report, include your game and mod versions, the item command, and the steps that caused the problem.

## License

[MIT](LICENSE), copyright 2026 LordBombardir.
