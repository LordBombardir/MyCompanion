#include "companion/component/util/StatusEffectId.h"

#include <array>
#include <utility>

namespace companion {

namespace {

using Id = MobEffectIds;
constexpr std::array kEffects{
    std::pair{"speed",                  Id::MovementSpeed      },
    std::pair{"slowness",               Id::MovementSlowdown   },
    std::pair{"haste",                  Id::DigSpeed           },
    std::pair{"mining_fatigue",         Id::DigSlowdown        },
    std::pair{"strength",               Id::DamageBoost        },
    std::pair{"instant_health",         Id::Heal               },
    std::pair{"instant_damage",         Id::Harm               },
    std::pair{"jump_boost",             Id::Jump               },
    std::pair{"nausea",                 Id::Confusion          },
    std::pair{"regeneration",           Id::Regeneration       },
    std::pair{"resistance",             Id::DamageResistance   },
    std::pair{"fire_resistance",        Id::FireResistance     },
    std::pair{"water_breathing",        Id::WaterBreathing     },
    std::pair{"invisibility",           Id::Invisibility       },
    std::pair{"blindness",              Id::Blindness          },
    std::pair{"night_vision",           Id::NightVision        },
    std::pair{"hunger",                 Id::Hunger             },
    std::pair{"weakness",               Id::Weakness           },
    std::pair{"poison",                 Id::Poison             },
    std::pair{"wither",                 Id::Wither             },
    std::pair{"health_boost",           Id::HealthBoost        },
    std::pair{"absorption",             Id::Absorption         },
    std::pair{"saturation",             Id::Saturation         },
    std::pair{"levitation",             Id::Levitation         },
    std::pair{"fatal_poison",           Id::FatalPoison        },
    std::pair{"conduit_power",          Id::ConduitPower       },
    std::pair{"slow_falling",           Id::SlowFalling        },
    std::pair{"bad_omen",               Id::BadOmen            },
    std::pair{"village_hero",           Id::VillageHero        },
    std::pair{"darkness",               Id::Darkness           },
    std::pair{"trial_omen",             Id::TrialOmen          },
    std::pair{"wind_charged",           Id::WindCharged        },
    std::pair{"weaving",                Id::Weaving            },
    std::pair{"oozing",                 Id::Oozing             },
    std::pair{"infested",               Id::Infested           },
    std::pair{"raid_omen",              Id::RaidOmen           },
    std::pair{"breath_of_the_nautilus", Id::BreathOfTheNautilus},
};

} // namespace

std::optional<MobEffectIds> StatusEffectId::parse(std::string_view name) {
    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    if (name == "hero_of_the_village") name = "village_hero";

    for (auto const& [id, effect] : kEffects) {
        if (name == id) return effect;
    }

    return std::nullopt;
}

std::string_view StatusEffectId::name(MobEffectIds effect) {
    for (auto const& [id, value] : kEffects) {
        if (effect == value) return id;
    }

    return {};
}

} // namespace companion
