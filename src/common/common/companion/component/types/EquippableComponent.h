#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/SoundEvent.h"

#include <mc/deps/shared_types/legacy/EquipmentSlot.h>

#include <optional>
#include <string>
#include <vector>

class Actor;

namespace companion {

/**
 * @brief Parsed and validated state of the `minecraft:equippable` component.
 */
struct Equippable {
    SharedTypes::Legacy::EquipmentSlot      slot;
    SoundEvent                              equipSound{SharedTypes::Legacy::LevelSoundEvent::EquipGeneric};
    std::optional<std::vector<std::string>> allowedEntities;
    bool                                    dispensable     = true;
    bool                                    swappable       = true;
    bool                                    damageOnHurt    = true;
    bool                                    equipOnInteract = false;
    bool                                    canBeSheared    = false;
    SoundEvent                              shearingSound{SharedTypes::Legacy::LevelSoundEvent::Shear};

    /**
     * @brief Checks if a specific entity is permitted to equip this item.
     * @param actor Target entity (player, mob, or armor stand).
     * @return true if allowedEntities is not specified (all entities allowed) or actor matches the criteria.
     */
    MYCOMPANION_NDAPI bool canBeEquippedBy(Actor const& actor) const;
};

/**
 * @brief Equipment component `minecraft:equippable` (Java Edition 1.21.2+).
 *
 * @details Allows an item or block to be equipped into a designated equipment/armor slot on a player or mob.
 * Implements right-click equipping with armor swapping, dispenser dispensing, interaction with mobs and
 * armor stands, shearing mechanics, and custom sound events.
 *
 * ### Supported parameters:
 * - `slot` (string, required):
 *   The slot to equip the item into. Valid values:
 *   `head`, `chest`, `legs`, `feet`, `body`, `mainhand`, `offhand`, `saddle`.
 *   `offhand` enables the player's second hand; `saddle` uses an entity's existing saddle slot.
 * - `equip_sound` (string | object, default `armor.equip_generic`):
 *   Server-side sound event played when the item is equipped. Can be a sound ID string
 *   (e.g., `"armor.equip_diamond"`) or a sound event object `{sound_id: string, range?: float}`.
 * - `allowed_entities` (string | list<string>, default: all entities):
 *   Restricts which entities can equip this item. Supports entity type IDs
 *   (`"minecraft:zombie"`, `"armor_stand"`), entity families (`"#undead"`, `"monster"`),
 *   and players (`"player"`, `"minecraft:player"`).
 * - `dispensable` (bool, default `true`):
 *   Whether the item can be equipped onto an entity/armor stand in front of a dispenser when activated.
 *   If `false`, the dispenser ejects the item into the world as a standard drop.
 * - `swappable` (bool, default `true`):
 *   Whether the item can be equipped or swapped into the target slot by right-clicking.
 *   Respects Curse of Binding on the currently equipped item.
 * - `damage_on_hurt` (bool, default `true`):
 *   Whether this item loses durability when the wearing entity takes damage.
 * - `equip_on_interact` (bool, default `false`):
 *   Whether this item can be equipped onto a target mob or armor stand by right-clicking them with the item.
 * - `can_be_sheared` (bool, default `false`):
 *   Whether this item can be unequipped from a mob by right-clicking with shears, dropping it as an item.
 * - `shearing_sound` (string | object, default `item.shears.snip`):
 *   Server-side sound event played when the item is sheared off an entity.
 *
 * ### Unsupported parameters:
 * - `asset_id` (string, format `assets/<namespace>/equipment/<id>.json`):
 *   Resource location of the equipment model in Java resource packs.
 *   - **Status**: [No plans to support] (Java Edition specific equipment model format;
 *     for the head slot, 3D blocks already render via @ref applyHeadBlockRenderPatch).
 *     Preserved in NBT for round-trip compatibility.
 * - `camera_overlay` (string, format `assets/<namespace>/textures/<id>`):
 *   First-person camera overlay texture (similar to wearing a carved pumpkin).
 *   - **Status**: [No plans to support] (Java Edition specific GUI/post-processing shader feature).
 *     Preserved in NBT for round-trip compatibility.
 *
 * ### Command examples:
 * @code
 * /give @s glass[equippable={slot:"head",equip_sound:"block.glass.break",dispensable:true}]
 * /give @s leather_leggings[equippable={slot:legs,asset_id:"minecraft:diamond"}]
 * /give @s emerald[equippable={slot:"offhand"}]
 * /give @s
 * emerald[equippable={slot:"saddle",allowed_entities:["minecraft:horse","minecraft:donkey"],equip_on_interact:true}]
 * /give @s carved_pumpkin[equippable={slot:"head",equip_on_interact:true,can_be_sheared:true}]
 * @endcode
 */
class EquippableComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "equippable";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_NDAPI static std::optional<Equippable> get(ItemStackBase const& stack);

    /// Converts a string slot name ("head", "chest", ...) into an EquipmentSlot enum value.
    MYCOMPANION_NDAPI static std::optional<SharedTypes::Legacy::EquipmentSlot> parseSlot(std::string_view name);

    /// Converts an EquipmentSlot enum value into its canonical string slot name.
    MYCOMPANION_NDAPI static std::string_view slotName(SharedTypes::Legacy::EquipmentSlot slot);
};

} // namespace companion
