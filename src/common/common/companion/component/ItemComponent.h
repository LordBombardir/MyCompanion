#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>
#include <optional>
#include <string_view>

class ItemStackBase;

namespace companion {

/**
 * @brief Abstract base class for all Java-style item Data Components.
 *
 * @details A component defines validation of raw NBT/SNBT/JSON data (@ref normalize),
 * persistence to an item stack (@ref apply), and removal from an item stack (@ref remove).
 *
 * By default, the canonical NBT value of a component is stored in
 * `mUserData["mycompanion:components"][<id>]`. Components that synchronize with
 * vanilla Bedrock fields (custom_name, lore, repair_cost, damage) override
 * apply() and remove() to write directly to native ItemStackBase structures.
 *
 * Concrete component classes provide static typed accessors
 * (e.g. `EquippableComponent::get(stack)`, `GliderComponent::has(stack)`).
 */
class ItemComponent {
public:
    ItemComponent(ItemComponent const&)            = delete;
    ItemComponent& operator=(ItemComponent const&) = delete;
    virtual ~ItemComponent()                       = default;

    /// Component identifier without namespace prefix (e.g. "rarity" for "minecraft:rarity").
    [[nodiscard]] virtual std::string_view getId() const = 0;

    /// Validates raw input value from SNBT/JSON and returns its canonical NBT tag form.
    [[nodiscard]] virtual ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const = 0;

    /// Applies the normalized component value to the item stack.
    MYCOMPANION_API virtual void apply(ItemStackBase& stack, CompoundTagVariant const& value) const;

    /// Removes the component from the item stack.
    MYCOMPANION_API virtual void remove(ItemStackBase& stack) const;

    /// Reads a snapshot for inspection. Native-backed components can report the current game value.
    MYCOMPANION_NDAPI virtual std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const;

    /// Tests an already normalized exact-value predicate without changing the
    /// stack. Native-backed components override this to read current game data.
    MYCOMPANION_NDAPI virtual bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const;

protected:
    ItemComponent() = default;

    /// Reads raw component tag from the item's mUserData.
    MYCOMPANION_NDAPI static CompoundTagVariant const* read(ItemStackBase const& stack, std::string_view id);
};

/**
 * @brief Base class for Java Edition "Unit" components.
 *
 * @details A unit component acts as a marker flag for a feature and has no internal properties.
 * The only valid value is an empty compound tag `{}` (CompoundTag).
 *
 * Component examples:
 * - `minecraft:glider` — enables elytra-like gliding mechanics
 * - `minecraft:unbreakable` — prevents item durability damage
 *
 * SNBT example: `diamond_sword[unbreakable={}]`
 */
class UnitComponent : public ItemComponent {
public:
    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;

protected:
    MYCOMPANION_NDAPI static bool isPresent(ItemStackBase const& stack, std::string_view id);
};

/**
 * @brief Base class for numeric integer components bounded to a [min, max] range.
 *
 * @details Validates integer values (int / int64) and enforces specified boundary constraints.
 *
 * Component examples:
 * - `minecraft:max_stack_size` (range: 1..99) — maximum stack size of the item
 * - `minecraft:max_damage` (range: 1..INT32_MAX) — maximum item durability
 * - `minecraft:repair_cost` (range: 0..INT32_MAX) — additional anvil repair cost
 *
 * SNBT example: `apple[max_stack_size=99]`
 */
class IntRangeComponent : public ItemComponent {
public:
    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;

protected:
    IntRangeComponent(std::int64_t min, std::int64_t max) : mMin(min), mMax(max) {}

    MYCOMPANION_NDAPI static std::optional<int> readInt(ItemStackBase const& stack, std::string_view id);

private:
    std::int64_t mMin;
    std::int64_t mMax;
};

/**
 * @brief Base class for boolean flag components.
 *
 * @details Serialized in NBT as a `ByteTag` with value `0` (false) or `1` (true).
 *
 * Component examples:
 * - `minecraft:enchantment_glint_override` — forcibly enables or disables enchantment glint
 *
 * SNBT example: `stick[enchantment_glint_override=true]`
 */
class BoolComponent : public ItemComponent {
public:
    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;

protected:
    MYCOMPANION_NDAPI static std::optional<bool> readBool(ItemStackBase const& stack, std::string_view id);
};

/**
 * @brief Base class for text-based components (JSON Text Component / raw string).
 *
 * @details Stores raw text data as a string, compound object, or list.
 * When applied to an item, it is formatted via @ref TextFormatter into a Bedrock
 * formatted string using section sign formatting codes `§`.
 *
 * Component examples:
 * - `minecraft:custom_name` — custom display name of the item
 * - `minecraft:item_name` — base item name
 * - `minecraft:lore` — list of lore lines
 *
 * SNBT example: `diamond[custom_name='"Legendary Diamond"']`
 */
class TextValueComponent : public ItemComponent {
public:
    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;
};

} // namespace companion
