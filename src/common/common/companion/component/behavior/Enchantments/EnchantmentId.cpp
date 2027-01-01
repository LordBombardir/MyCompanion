#include "companion/component/behavior/Enchantments/EnchantmentId.h"

#include <array>
#include <utility>

namespace companion {

using EnchantmentType = Enchant::Type;

static constexpr std::array EnchantmentEntries = {
    std::pair{EnchantmentType::Protection,           "protection"           },
    std::pair{EnchantmentType::FireProtection,       "fire_protection"      },
    std::pair{EnchantmentType::FeatherFalling,       "feather_falling"      },
    std::pair{EnchantmentType::BlastProtection,      "blast_protection"     },
    std::pair{EnchantmentType::ProjectileProtection, "projectile_protection"},
    std::pair{EnchantmentType::Thorns,               "thorns"               },
    std::pair{EnchantmentType::Respiration,          "respiration"          },
    std::pair{EnchantmentType::DepthStrider,         "depth_strider"        },
    std::pair{EnchantmentType::AquaAffinity,         "aqua_affinity"        },
    std::pair{EnchantmentType::Sharpness,            "sharpness"            },
    std::pair{EnchantmentType::Smite,                "smite"                },
    std::pair{EnchantmentType::BaneOfArthropods,     "bane_of_arthropods"   },
    std::pair{EnchantmentType::Knockback,            "knockback"            },
    std::pair{EnchantmentType::FireAspect,           "fire_aspect"          },
    std::pair{EnchantmentType::Looting,              "looting"              },
    std::pair{EnchantmentType::Efficiency,           "efficiency"           },
    std::pair{EnchantmentType::SilkTouch,            "silk_touch"           },
    std::pair{EnchantmentType::Unbreaking,           "unbreaking"           },
    std::pair{EnchantmentType::Fortune,              "fortune"              },
    std::pair{EnchantmentType::Power,                "power"                },
    std::pair{EnchantmentType::Punch,                "punch"                },
    std::pair{EnchantmentType::Flame,                "flame"                },
    std::pair{EnchantmentType::Infinity,             "infinity"             },
    std::pair{EnchantmentType::LuckOfTheSea,         "luck_of_the_sea"      },
    std::pair{EnchantmentType::Lure,                 "lure"                 },
    std::pair{EnchantmentType::FrostWalker,          "frost_walker"         },
    std::pair{EnchantmentType::Mending,              "mending"              },
    std::pair{EnchantmentType::CurseOfBinding,       "binding"              },
    std::pair{EnchantmentType::CurseOfVanishing,     "vanishing"            },
    std::pair{EnchantmentType::Impaling,             "impaling"             },
    std::pair{EnchantmentType::Riptide,              "riptide"              },
    std::pair{EnchantmentType::Loyalty,              "loyalty"              },
    std::pair{EnchantmentType::Channeling,           "channeling"           },
    std::pair{EnchantmentType::Multishot,            "multishot"            },
    std::pair{EnchantmentType::Piercing,             "piercing"             },
    std::pair{EnchantmentType::QuickCharge,          "quick_charge"         },
    std::pair{EnchantmentType::SoulSpeed,            "soul_speed"           },
    std::pair{EnchantmentType::SwiftSneak,           "swift_sneak"          },
    std::pair{EnchantmentType::WindBurst,            "wind_burst"           },
    std::pair{EnchantmentType::Density,              "density"              },
    std::pair{EnchantmentType::Breach,               "breach"               },
    std::pair{EnchantmentType::Lunge,                "lunge"                },
};

std::optional<Enchant::Type> EnchantmentId::fromName(std::string_view name) {
    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    if (name == "binding_curse") return EnchantmentType::CurseOfBinding;
    if (name == "vanishing_curse") return EnchantmentType::CurseOfVanishing;

    for (auto const& [type, id] : EnchantmentEntries) {
        if (name == id) return type;
    }

    return std::nullopt;
}

std::string_view EnchantmentId::name(Enchant::Type type) {
    if (type == EnchantmentType::CurseOfBinding) return "binding_curse";
    if (type == EnchantmentType::CurseOfVanishing) return "vanishing_curse";

    for (auto const& [candidate, id] : EnchantmentEntries) {
        if (type == candidate) return id;
    }

    return {};
}

} // namespace companion
