#include "mod/component/types/EquippableComponent.h"

#include "mod/component/util/NbtUtils.h"

#include <fmt/format.h>

#include <array>
#include <utility>

namespace companion {

namespace {

using SharedTypes::Legacy::EquipmentSlot;

// clang-format off
constexpr std::array<std::pair<std::string_view, EquipmentSlot>, 8> kSlots{{
    {"head",     EquipmentSlot::Head    },
    {"chest",    EquipmentSlot::Torso   },
    {"legs",     EquipmentSlot::Legs    },
    {"feet",     EquipmentSlot::Feet    },
    {"body",     EquipmentSlot::Body    },
    {"mainhand", EquipmentSlot::Mainhand},
    {"offhand",  EquipmentSlot::Offhand },
    {"saddle",   EquipmentSlot::Saddle  },
}};

struct BoolField {
    std::string_view name;
    bool             defaultValue;
    bool Equippable::* member;
};

constexpr std::array<BoolField, 5> kBoolFields{{
    {"dispensable",       true,  &Equippable::dispensable    },
    {"swappable",         true,  &Equippable::swappable      },
    {"damage_on_hurt",    true,  &Equippable::damageOnHurt   },
    {"equip_on_interact", false, &Equippable::equipOnInteract},
    {"can_be_sheared",    false, &Equippable::canBeSheared   },
}};

// Not supported by Bedrock, stored as-is.
constexpr std::array<std::string_view, 5> kPassThroughFields{
    "equip_sound",
    "asset_id",
    "camera_overlay",
    "shearing_sound",
    "allowed_entities",
};

// clang-format on

bool isPassThroughValueValid(std::string_view key, CompoundTagVariant const& value) {
    if (value.is_string()) return true;
    // allowed_entities may also be a list of ids; sounds may be inline sound events {sound_id:..., range:...}.
    if (key == "allowed_entities") return value.is_array();
    if (key == "equip_sound" || key == "shearing_sound") return value.is_object();
    return false;
}

} // namespace

std::optional<EquipmentSlot> EquippableComponent::parseSlot(std::string_view name) {
    for (auto const& [slotName, slot] : kSlots) {
        if (slotName == name) {
            return slot;
        }
    }

    return std::nullopt;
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
        for (auto const& field : kBoolFields) {
            if (key == field.name) {
                auto parsed = nbt::toBool(fieldValue, key);
                if (!parsed) {
                    return ll::forwardError(parsed.error());
                }

                result[key] = *parsed;
                handled     = true;
            }
        }

        for (auto field : kPassThroughFields) {
            if (key == field) {
                if (!isPassThroughValueValid(key, fieldValue)) {
                    return ll::makeStringError(fmt::format("{}: unexpected value type", key));
                }

                result[key] = fieldValue;
                handled     = true;
            }
        }

        if (!handled) {
            return ll::makeStringError(fmt::format("unknown field '{}'", key));
        }
    }

    for (auto const& field : kBoolFields) {
        if (!result.contains(field.name)) {
            result[field.name] = field.defaultValue;
        }
    }

    return result;
}

std::optional<Equippable> EquippableComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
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
    for (auto const& field : kBoolFields) {
        bool flag = field.defaultValue;
        if (auto const* fieldValue = nbt::find(tag, field.name)) {
            flag = nbt::toBool(*fieldValue, field.name).value_or(field.defaultValue);
        }

        result.*field.member = flag;
    }

    return result;
}

} // namespace companion
