#include "companion/component/util/StatusEffectId.h"

#include <array>
#include <utility>

namespace companion {

using StatusEffectEnum = MobEffectIds;

static constexpr std::array StatusEffects{
    std::pair{"speed",                  StatusEffectEnum::MovementSpeed      },
    std::pair{"slowness",               StatusEffectEnum::MovementSlowdown   },
    std::pair{"haste",                  StatusEffectEnum::DigSpeed           },
    std::pair{"mining_fatigue",         StatusEffectEnum::DigSlowdown        },
    std::pair{"strength",               StatusEffectEnum::DamageBoost        },
    std::pair{"instant_health",         StatusEffectEnum::Heal               },
    std::pair{"instant_damage",         StatusEffectEnum::Harm               },
    std::pair{"jump_boost",             StatusEffectEnum::Jump               },
    std::pair{"nausea",                 StatusEffectEnum::Confusion          },
    std::pair{"regeneration",           StatusEffectEnum::Regeneration       },
    std::pair{"resistance",             StatusEffectEnum::DamageResistance   },
    std::pair{"fire_resistance",        StatusEffectEnum::FireResistance     },
    std::pair{"water_breathing",        StatusEffectEnum::WaterBreathing     },
    std::pair{"invisibility",           StatusEffectEnum::Invisibility       },
    std::pair{"blindness",              StatusEffectEnum::Blindness          },
    std::pair{"night_vision",           StatusEffectEnum::NightVision        },
    std::pair{"hunger",                 StatusEffectEnum::Hunger             },
    std::pair{"weakness",               StatusEffectEnum::Weakness           },
    std::pair{"poison",                 StatusEffectEnum::Poison             },
    std::pair{"wither",                 StatusEffectEnum::Wither             },
    std::pair{"health_boost",           StatusEffectEnum::HealthBoost        },
    std::pair{"absorption",             StatusEffectEnum::Absorption         },
    std::pair{"saturation",             StatusEffectEnum::Saturation         },
    std::pair{"levitation",             StatusEffectEnum::Levitation         },
    std::pair{"fatal_poison",           StatusEffectEnum::FatalPoison        },
    std::pair{"conduit_power",          StatusEffectEnum::ConduitPower       },
    std::pair{"slow_falling",           StatusEffectEnum::SlowFalling        },
    std::pair{"bad_omen",               StatusEffectEnum::BadOmen            },
    std::pair{"village_hero",           StatusEffectEnum::VillageHero        },
    std::pair{"darkness",               StatusEffectEnum::Darkness           },
    std::pair{"trial_omen",             StatusEffectEnum::TrialOmen          },
    std::pair{"wind_charged",           StatusEffectEnum::WindCharged        },
    std::pair{"weaving",                StatusEffectEnum::Weaving            },
    std::pair{"oozing",                 StatusEffectEnum::Oozing             },
    std::pair{"infested",               StatusEffectEnum::Infested           },
    std::pair{"raid_omen",              StatusEffectEnum::RaidOmen           },
    std::pair{"breath_of_the_nautilus", StatusEffectEnum::BreathOfTheNautilus},
};

std::optional<MobEffectIds> StatusEffectId::parse(std::string_view name) {
    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    if (name == "hero_of_the_village") name = "village_hero";

    for (auto const& [id, effect] : StatusEffects) {
        if (name == id) return effect;
    }

    return std::nullopt;
}

std::string_view StatusEffectId::name(MobEffectIds effect) {
    for (auto const& [id, value] : StatusEffects) {
        if (effect == value) return id;
    }

    return {};
}

} // namespace companion
