#include "companion/component/types/DamageResistantComponent.h"

#include "companion/component/util/DamageCauseId.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/actor/ActorDamageSource.h>

#include <array>
#include <utility>

namespace companion {

using DamageResistantGroup = DamageResistance::Group;
using DamageResistantCause = SharedTypes::Legacy::ActorDamageCause;

static constexpr std::array DamageResistantGroups{
    std::pair{"#minecraft:is_fire",       DamageResistantGroup::Fire      },
    std::pair{"#minecraft:is_explosion",  DamageResistantGroup::Explosion },
    std::pair{"#minecraft:is_projectile", DamageResistantGroup::Projectile},
    std::pair{"#minecraft:is_fall",       DamageResistantGroup::Fall      },
    std::pair{"#minecraft:is_drowning",   DamageResistantGroup::Drowning  },
    std::pair{"#minecraft:is_freezing",   DamageResistantGroup::Freezing  },
    std::pair{"#minecraft:is_lightning",  DamageResistantGroup::Lightning },
};

static std::optional<DamageResistance> parseTypes(std::string_view name) {
    for (auto const& [id, group] : DamageResistantGroups) {
        if (name == id) return DamageResistance{group};
    }

    if (!name.starts_with("#bedrock:")) return std::nullopt;

    name.remove_prefix(9);

    auto cause = DamageCauseId::parse(name);
    return cause ? std::optional{DamageResistance{DamageResistantGroup::Cause, *cause}} : std::nullopt;
}

bool DamageResistance::matches(ActorDamageSource const& source) const {
    auto const cause = source.mCause;

    switch (mGroup) {
    case DamageResistantGroup::Fire:
        return source.isFire() || cause == DamageResistantCause::Magma || cause == DamageResistantCause::Campfire
            || cause == DamageResistantCause::SoulCampfire;
    case DamageResistantGroup::Explosion:
        return cause == DamageResistantCause::BlockExplosion || cause == DamageResistantCause::EntityExplosion
            || cause == DamageResistantCause::Fireworks;
    case DamageResistantGroup::Projectile:
        return cause == DamageResistantCause::Projectile;
    case DamageResistantGroup::Fall:
        return source.isFallDamage();
    case DamageResistantGroup::Drowning:
        return cause == DamageResistantCause::Drowning;
    case DamageResistantGroup::Freezing:
        return cause == DamageResistantCause::Freezing;
    case DamageResistantGroup::Lightning:
        return cause == DamageResistantCause::Lightning;
    case DamageResistantGroup::Cause:
        return cause == mCause;
    }

    return false;
}

CompoundTagVariant DamageResistance::toNbt() const {
    CompoundTag result;
    if (mGroup == Group::Cause) {
        auto const causeName = DamageCauseId::name(mCause);
        if (causeName.empty()) {
            return CompoundTagVariant{};
        }

        result["types"] = StringTag{"#bedrock:" + std::string{causeName}};
        return CompoundTagVariant{std::move(result)};
    }

    for (auto const& [id, group] : DamageResistantGroups) {
        if (group == mGroup) {
            result["types"] = StringTag{std::string{id}};
            return CompoundTagVariant{std::move(result)};
        }
    }

    return CompoundTagVariant{};
}

ll::Expected<CompoundTagVariant> DamageResistantComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) return ll::makeStringError("damage_resistant: expected a compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "types") return ll::makeStringError("damage_resistant: unknown field " + key);
    }

    auto const* types = nbt::find(tag, "types");
    if (!types || !types->is_string() || !parseTypes(types->get<StringTag>())) {
        return ll::makeStringError("damage_resistant.types: expected a supported #minecraft group or #bedrock cause");
    }

    return raw;
}

std::optional<DamageResistance> DamageResistantComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, Id);
    if (!value || !value->is_object()) return std::nullopt;

    auto const* types = nbt::find(value->get<CompoundTag>(), "types");
    return types && types->is_string() ? parseTypes(types->get<StringTag>()) : std::nullopt;
}

} // namespace companion
