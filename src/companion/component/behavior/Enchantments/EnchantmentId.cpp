#include "companion/component/behavior/Enchantments/EnchantmentId.h"

#include <array>
#include <utility>

namespace companion {

namespace {

using Type                         = Enchant::Type;
constexpr std::array kEnchantments = {
    std::pair{Type::Protection,           "protection"           },
    std::pair{Type::FireProtection,       "fire_protection"      },
    std::pair{Type::FeatherFalling,       "feather_falling"      },
    std::pair{Type::BlastProtection,      "blast_protection"     },
    std::pair{Type::ProjectileProtection, "projectile_protection"},
    std::pair{Type::Thorns,               "thorns"               },
    std::pair{Type::Respiration,          "respiration"          },
    std::pair{Type::DepthStrider,         "depth_strider"        },
    std::pair{Type::AquaAffinity,         "aqua_affinity"        },
    std::pair{Type::Sharpness,            "sharpness"            },
    std::pair{Type::Smite,                "smite"                },
    std::pair{Type::BaneOfArthropods,     "bane_of_arthropods"   },
    std::pair{Type::Knockback,            "knockback"            },
    std::pair{Type::FireAspect,           "fire_aspect"          },
    std::pair{Type::Looting,              "looting"              },
    std::pair{Type::Efficiency,           "efficiency"           },
    std::pair{Type::SilkTouch,            "silk_touch"           },
    std::pair{Type::Unbreaking,           "unbreaking"           },
    std::pair{Type::Fortune,              "fortune"              },
    std::pair{Type::Power,                "power"                },
    std::pair{Type::Punch,                "punch"                },
    std::pair{Type::Flame,                "flame"                },
    std::pair{Type::Infinity,             "infinity"             },
    std::pair{Type::LuckOfTheSea,         "luck_of_the_sea"      },
    std::pair{Type::Lure,                 "lure"                 },
    std::pair{Type::FrostWalker,          "frost_walker"         },
    std::pair{Type::Mending,              "mending"              },
    std::pair{Type::CurseOfBinding,       "binding"              },
    std::pair{Type::CurseOfVanishing,     "vanishing"            },
    std::pair{Type::Impaling,             "impaling"             },
    std::pair{Type::Riptide,              "riptide"              },
    std::pair{Type::Loyalty,              "loyalty"              },
    std::pair{Type::Channeling,           "channeling"           },
    std::pair{Type::Multishot,            "multishot"            },
    std::pair{Type::Piercing,             "piercing"             },
    std::pair{Type::QuickCharge,          "quick_charge"         },
    std::pair{Type::SoulSpeed,            "soul_speed"           },
    std::pair{Type::SwiftSneak,           "swift_sneak"          },
    std::pair{Type::WindBurst,            "wind_burst"           },
    std::pair{Type::Density,              "density"              },
    std::pair{Type::Breach,               "breach"               },
    std::pair{Type::Lunge,                "lunge"                },
};

} // namespace

std::optional<Enchant::Type> EnchantmentId::fromName(std::string_view name) {
    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    if (name == "binding_curse") return Type::CurseOfBinding;
    if (name == "vanishing_curse") return Type::CurseOfVanishing;
    for (auto const& [type, id] : kEnchantments) {
        if (name == id) return type;
    }

    return std::nullopt;
}

std::string_view EnchantmentId::name(Enchant::Type type) {
    if (type == Type::CurseOfBinding) return "binding_curse";
    if (type == Type::CurseOfVanishing) return "vanishing_curse";
    for (auto const& [candidate, id] : kEnchantments) {
        if (type == candidate) return id;
    }

    return {};
}

} // namespace companion
