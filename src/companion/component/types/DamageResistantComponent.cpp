#include "companion/component/types/DamageResistantComponent.h"

#include "companion/component/util/DamageCauseId.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/actor/ActorDamageSource.h>

#include <array>
#include <utility>

namespace companion {

namespace {

using Group = DamageResistance::Group;
using Cause = SharedTypes::Legacy::ActorDamageCause;

constexpr std::array kGroups{
    std::pair{"#minecraft:is_fire",       Group::Fire      },
    std::pair{"#minecraft:is_explosion",  Group::Explosion },
    std::pair{"#minecraft:is_projectile", Group::Projectile},
    std::pair{"#minecraft:is_fall",       Group::Fall      },
    std::pair{"#minecraft:is_drowning",   Group::Drowning  },
    std::pair{"#minecraft:is_freezing",   Group::Freezing  },
    std::pair{"#minecraft:is_lightning",  Group::Lightning },
};

std::optional<DamageResistance> parseTypes(std::string_view name) {
    for (auto const& [id, group] : kGroups) {
        if (name == id) return DamageResistance{group};
    }

    if (!name.starts_with("#bedrock:")) return std::nullopt;

    name.remove_prefix(9);

    auto cause = DamageCauseId::parse(name);
    return cause ? std::optional{DamageResistance{Group::Cause, *cause}} : std::nullopt;
}

} // namespace

bool DamageResistance::matches(ActorDamageSource const& source) const {
    auto const cause = source.mCause;

    switch (mGroup) {
    case Group::Fire:
        return source.isFire() || cause == Cause::Magma || cause == Cause::Campfire || cause == Cause::SoulCampfire;
    case Group::Explosion:
        return cause == Cause::BlockExplosion || cause == Cause::EntityExplosion || cause == Cause::Fireworks;
    case Group::Projectile:
        return cause == Cause::Projectile;
    case Group::Fall:
        return source.isFallDamage();
    case Group::Drowning:
        return cause == Cause::Drowning;
    case Group::Freezing:
        return cause == Cause::Freezing;
    case Group::Lightning:
        return cause == Cause::Lightning;
    case Group::Cause:
        return cause == mCause;
    }
    return false;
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
    auto const* value = read(stack, kId);
    if (!value || !value->is_object()) return std::nullopt;

    auto const* types = nbt::find(value->get<CompoundTag>(), "types");
    return types && types->is_string() ? parseTypes(types->get<StringTag>()) : std::nullopt;
}

} // namespace companion
