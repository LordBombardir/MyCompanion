#pragma once

#include <ll/api/Expected.h>

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>
#include <optional>
#include <string_view>

class ItemStackBase;

namespace companion {

// Base class of all Java-style item components.
//
// A component knows how to validate its raw value (parsed from SNBT or JSON) and how to store it on an item.
// By default the canonical value is stored in mUserData["mycompanion:components"][<id>];
// components backed by vanilla item data (custom name, lore, ...) override apply()/remove().
// Concrete components additionally provide static typed accessors (e.g. EquippableComponent::get(stack)).
class ItemComponent {
public:
    ItemComponent(ItemComponent const&)            = delete;
    ItemComponent& operator=(ItemComponent const&) = delete;
    virtual ~ItemComponent()                       = default;

    // Id without namespace, e.g. "rarity" for "minecraft:rarity".
    [[nodiscard]] virtual std::string_view getId() const = 0;

    // Validates the raw value and returns its canonical NBT form.
    [[nodiscard]] virtual ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const = 0;

    // Stores an already normalized value on the item.
    virtual void apply(ItemStackBase& stack, CompoundTagVariant const& value) const;

    // Removes the component from the item.
    virtual void remove(ItemStackBase& stack) const;

protected:
    ItemComponent() = default;

    [[nodiscard]] static CompoundTagVariant const* read(ItemStackBase const& stack, std::string_view id);
};

// Java "Unit" component: the only valid value is an empty compound {} (glider, unbreakable).
class UnitComponent : public ItemComponent {
public:
    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;

protected:
    [[nodiscard]] static bool isPresent(ItemStackBase const& stack, std::string_view id);
};

// Integer component limited to [min, max].
class IntRangeComponent : public ItemComponent {
public:
    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;

protected:
    IntRangeComponent(std::int64_t min, std::int64_t max) : mMin(min), mMax(max) {}

    [[nodiscard]] static std::optional<int> readInt(ItemStackBase const& stack, std::string_view id);

private:
    std::int64_t mMin;
    std::int64_t mMax;
};

// Boolean component (stored as Byte 0/1).
class BoolComponent : public ItemComponent {
public:
    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;

protected:
    [[nodiscard]] static std::optional<bool> readBool(ItemStackBase const& stack, std::string_view id);
};

// Text component value (string, compound or list), stored as-is.
class TextValueComponent : public ItemComponent {
public:
    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const final;
};

} // namespace companion
