#include "companion/component/types/EquippableComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/world/actor/Actor.h>

#include <fmt/format.h>

#include <array>
#include <cmath>
#include <utility>

namespace companion {

using EquippableSlot = SharedTypes::Legacy::EquipmentSlot;

// clang-format off
static constexpr std::array<std::pair<std::string_view, EquippableSlot>, 8> EquippableSlots{{
    {"head",     EquippableSlot::Head    },
    {"chest",    EquippableSlot::Torso   },
    {"legs",     EquippableSlot::Legs    },
    {"feet",     EquippableSlot::Feet    },
    {"body",     EquippableSlot::Body    },
    {"mainhand", EquippableSlot::Mainhand},
    {"offhand",  EquippableSlot::Offhand },
    {"saddle",   EquippableSlot::Saddle  },
}};

struct EquippableBoolField {
    std::string_view name;
    bool             defaultValue;
    bool Equippable::* member;
};

static constexpr std::array<EquippableBoolField, 5> EquippableBoolFields{{
    {"dispensable",       true,  &Equippable::dispensable    },
    {"swappable",         true,  &Equippable::swappable      },
    {"damage_on_hurt",    true,  &Equippable::damageOnHurt   },
    {"equip_on_interact", false, &Equippable::equipOnInteract},
    {"can_be_sheared",    false, &Equippable::canBeSheared   },
}};

// Remaining client-only/vanilla fields stored as-is for round-tripping.
static constexpr std::array<std::string_view, 2> EquippablePassThroughFields{
    "asset_id",
    "camera_overlay",
};
// clang-format on

static bool isPassThroughValueValid(CompoundTagVariant const& value) { return value.is_string(); }

bool Equippable::canBeEquippedBy(Actor const& actor) const {
    if (!allowedEntities.has_value() || allowedEntities->empty()) {
        return true;
    }

    std::string const& typeName   = actor.getTypeName();
    std::string_view   identifier = typeName;
    if (identifier.starts_with("minecraft:")) {
        identifier.remove_prefix(10);
    }

    bool const isPlayer = actor.isPlayer();

    for (std::string const& allowed : *allowedEntities) {
        std::string_view cleaned = allowed;

        bool const isTagPrefix = cleaned.starts_with('#');
        if (isTagPrefix) {
            cleaned.remove_prefix(1);
        }
        if (cleaned.starts_with("minecraft:")) {
            cleaned.remove_prefix(10);
        }

        if (allowed == typeName || cleaned == identifier) {
            return true;
        }

        if (isPlayer && (cleaned == "player" || allowed == "minecraft:player")) {
            return true;
        }

        if (!cleaned.empty() && actor.hasFamily(cleaned)) {
            return true;
        }
    }

    return false;
}

std::optional<EquippableSlot> EquippableComponent::parseSlot(std::string_view name) {
    for (auto const& [slotName, slot] : EquippableSlots) {
        if (slotName == name) {
            return slot;
        }
    }

    return std::nullopt;
}

std::string_view EquippableComponent::slotName(EquippableSlot slot) {
    for (auto const& [name, value] : EquippableSlots) {
        if (value == slot) {
            return name;
        }
    }

    return {};
}

ll::Expected<CompoundTagVariant> EquippableComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) {
        return ll::makeStringError("expected a compound {slot:<slot>, ...}");
    }

    auto const& tag  = raw.get<CompoundTag>();
    auto const* slot = nbt::find(tag, "slot");
    if (!slot) {
        return ll::makeStringError("missing field 'slot'");
    }

    auto slotName = nbt::toString(*slot, "slot");
    if (!slotName) {
        return ll::forwardError(slotName.error());
    }

    if (!parseSlot(*slotName)) {
        return ll::makeStringError(fmt::format("slot: unknown equipment slot '{}'", *slotName));
    }

    CompoundTagVariant result = CompoundTagVariant::object();
    result["slot"]            = std::move(*slotName);

    for (auto const& [key, fieldValue] : tag.mTags) {
        if (key == "slot") continue;

        bool handled = false;
        for (auto const& field : EquippableBoolFields) {
            if (key == field.name) {
                auto parsed = nbt::toBool(fieldValue, key);
                if (!parsed) {
                    return ll::forwardError(parsed.error());
                }

                result[key] = *parsed;
                handled     = true;
                break;
            }
        }

        if (handled) continue;

        if (key == "equip_sound" || key == "shearing_sound") {
            if (fieldValue.is_string()) {
                result[key] = fieldValue.get<StringTag>();
                handled     = true;
            } else if (fieldValue.is_object()) {
                auto const& obj        = fieldValue.get<CompoundTag>();
                auto const* soundIdTag = nbt::find(obj, "sound_id");
                if (!soundIdTag || !soundIdTag->is_string()) {
                    return ll::makeStringError(fmt::format("{}: expected object with string 'sound_id'", key));
                }

                CompoundTagVariant soundObj = CompoundTagVariant::object();
                soundObj["sound_id"]        = soundIdTag->get<StringTag>();
                if (auto const* rangeTag = nbt::find(obj, "range")) {
                    auto parsedRange = nbt::toFloat(*rangeTag, "range");
                    if (!parsedRange || !std::isfinite(*parsedRange) || *parsedRange < 0.0f) {
                        return ll::makeStringError(fmt::format("{}.range: expected a finite non-negative number", key));
                    }

                    soundObj["range"] = *parsedRange;
                }

                result[key] = std::move(soundObj);
                handled     = true;
            } else {
                return ll::makeStringError(
                    fmt::format("{}: expected string or object {{sound_id:<string>, range:<float>}}", key)
                );
            }
        } else if (key == "allowed_entities") {
            if (fieldValue.is_string()) {
                result[key] = fieldValue.get<StringTag>();
                handled     = true;
            } else if (fieldValue.is_array()) {
                auto const&        arr  = fieldValue.get<ListTag>();
                CompoundTagVariant list = CompoundTagVariant::array();
                for (auto const& item : arr) {
                    if (!item.is_string()) {
                        return ll::makeStringError("allowed_entities: expected string or list of string entity ids");
                    }

                    list.push_back(item.get<StringTag>());
                }

                result[key] = std::move(list);
                handled     = true;
            } else {
                return ll::makeStringError("allowed_entities: expected string or list of string entity ids");
            }
        }

        if (handled) continue;

        for (auto field : EquippablePassThroughFields) {
            if (key == field) {
                if (!isPassThroughValueValid(fieldValue)) {
                    return ll::makeStringError(fmt::format("{}: unexpected value type", key));
                }

                result[key] = fieldValue;
                handled     = true;
                break;
            }
        }

        if (!handled) {
            return ll::makeStringError(fmt::format("unknown field '{}'", key));
        }
    }

    for (auto const& field : EquippableBoolFields) {
        if (!result.contains(field.name)) {
            result[field.name] = field.defaultValue;
        }
    }

    return result;
}

std::optional<Equippable> EquippableComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, Id);
    if (!value || !value->is_object()) {
        return std::nullopt;
    }

    auto const& tag  = value->get<CompoundTag>();
    auto const* slot = nbt::find(tag, "slot");
    if (!slot || !slot->is_string()) {
        return std::nullopt;
    }

    auto const parsedSlot = parseSlot(std::string_view{slot->get<StringTag>()});
    if (!parsedSlot) {
        return std::nullopt;
    }

    Equippable result{*parsedSlot};
    for (auto const& field : EquippableBoolFields) {
        bool flag = field.defaultValue;
        if (auto const* fieldValue = nbt::find(tag, field.name)) {
            flag = nbt::toBool(*fieldValue, field.name).value_or(field.defaultValue);
        }

        result.*field.member = flag;
    }

    if (auto const* eqSoundTag = nbt::find(tag, "equip_sound")) {
        if (eqSoundTag->is_string()) {
            result.equipSound = SoundEvent::fromString(std::string_view{eqSoundTag->get<StringTag>()});
        } else if (eqSoundTag->is_object()) {
            auto const& obj = eqSoundTag->get<CompoundTag>();
            if (auto const* sid = nbt::find(obj, "sound_id"); sid && sid->is_string()) {
                std::optional<float> rangeVal;
                if (auto const* r = nbt::find(obj, "range")) {
                    rangeVal = nbt::toFloat(*r, "range").value_or(0.0f);
                }
                result.equipSound = SoundEvent::fromString(std::string_view{sid->get<StringTag>()}, rangeVal);
            }
        }
    }

    if (auto const* allowedTag = nbt::find(tag, "allowed_entities")) {
        if (allowedTag->is_string()) {
            result.allowedEntities =
                std::vector<std::string>{std::string{std::string_view{allowedTag->get<StringTag>()}}};
        } else if (allowedTag->is_array()) {
            std::vector<std::string> entities;
            for (auto const& item : allowedTag->get<ListTag>()) {
                if (item.is_string()) {
                    entities.emplace_back(std::string_view{item.get<StringTag>()});
                }
            }

            result.allowedEntities = std::move(entities);
        }
    }

    if (auto const* shSoundTag = nbt::find(tag, "shearing_sound")) {
        if (shSoundTag->is_string()) {
            result.shearingSound = SoundEvent::fromString(std::string_view{shSoundTag->get<StringTag>()});
        } else if (shSoundTag->is_object()) {
            auto const& obj = shSoundTag->get<CompoundTag>();
            if (auto const* sid = nbt::find(obj, "sound_id"); sid && sid->is_string()) {
                std::optional<float> rangeVal;
                if (auto const* r = nbt::find(obj, "range")) {
                    rangeVal = nbt::toFloat(*r, "range").value_or(0.0f);
                }

                result.shearingSound = SoundEvent::fromString(std::string_view{sid->get<StringTag>()}, rangeVal);
            }
        }
    }

    return result;
}

} // namespace companion
