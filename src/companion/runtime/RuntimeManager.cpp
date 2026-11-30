#include "companion/runtime/RuntimeManager.h"
#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"
#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"
#include "companion/component/behavior/Consumable/ConsumableUseNetwork.h"
#include "companion/component/behavior/CookingFuel/FurnaceCookingContext.h"
#include "companion/network/sound/RangedSoundPackets.h"

#include "companion/component/behavior/Compostable/CompostableBehavior.h"
#include "companion/component/behavior/Dye/DyeRuntime.h"
#include "companion/component/behavior/Enchantable/EnchantableRuntime.h"
#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/behavior/Equippable/EquipmentValidation.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/Food/FoodBehavior.h"
#include "companion/component/behavior/Glider/GliderHooks.h"
#include "companion/component/behavior/Instrument/InstrumentUseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingNetwork.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/behavior/MaxDamage/MaxDamageHooks.h"
#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"
#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"
#include "companion/integration/actor/ArmorDamageHooks.h"
#include "companion/integration/block/BlockActorDataHooks.h"
#include "companion/integration/inventory/TransferContextHooks.h"
#include "companion/integration/item/FireworkHooks.h"
#include "companion/interop/PredictivePlayerSound.h"

#ifdef LL_PLAT_C
#include "companion/component/behavior/Consumable/ConsumableEquipmentQuery.h"
#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include "companion/component/behavior/CustomModelData/CustomModelDataRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"
#include "companion/component/behavior/UseCooldown/ClientHooks.h"
#include "companion/integration/actor/AnimationPoseHooks.h"
#include "companion/integration/inventory/ContainerTransferHooks.h"
#include "companion/integration/network/ConnectionHooks.h"
#include "companion/integration/render/DisplayedItemHooks.h"
#include "companion/integration/render/ItemRendererHooks.h"
#include "companion/integration/ui/ItemBindingHooks.h"
#include "companion/patch/Consumable/UseAnimationPatch.h"
#include "companion/patch/InteractAnimation/FirstPersonSwingPatch.h"
#include "companion/patch/ItemModel/DroppedItemReadPatch.h"
#endif

#include <array>
#include <cstddef>

namespace companion {

namespace {

struct RuntimeModule {
    ll::Expected<> (*mEnable)();
    void (*mDisable)();
};

// Exported hooks use LL_AUTO_* registration. Stateful services, signature hooks
// and patches have an explicit lifecycle with rollback in reverse order.
constexpr std::array kModules = {
#ifdef LL_PLAT_C
    RuntimeModule{registerClientConnectionHooks,          unregisterClientConnectionHooks         },
#endif
    RuntimeModule{enableProfileRuntime,                   disableProfileRuntime                   },
    RuntimeModule{enableRangedSoundNetwork,               disableRangedSoundNetwork               },
    RuntimeModule{enableConsumableUseNetwork,             disableConsumableUseNetwork             },
#ifdef LL_PLAT_C
    RuntimeModule{registerItemRendererHooks,              unregisterItemRendererHooks             },
    RuntimeModule{registerItemRenderCallHook,             unregisterItemRenderCallHook            },
    RuntimeModule{registerActorShadowHook,                unregisterActorShadowHook               },
    RuntimeModule{registerProfileSkullRenderHooks,        unregisterProfileSkullRenderHooks       },
    RuntimeModule{registerItemBindingHooks,               unregisterItemBindingHooks              },
    RuntimeModule{registerAnimationPoseHooks,             unregisterAnimationPoseHooks            },
    RuntimeModule{registerBoneChannelHook,                unregisterBoneChannelHook               },
    RuntimeModule{registerConsumablePlayerAnimationHooks, unregisterConsumablePlayerAnimationHooks},
    RuntimeModule{enableCustomModelDataRuntime,           disableCustomModelDataRuntime           },
    RuntimeModule{applyItemModelDroppedPatch,             restoreItemModelDroppedPatch            },
    RuntimeModule{enableLodestoneCompassRuntime,          disableLodestoneCompassRuntime          },
    RuntimeModule{registerDisplayedItemHooks,             unregisterDisplayedItemHooks            },
    RuntimeModule{enableTooltipRuntime,                   disableTooltipRuntime                   },
    RuntimeModule{applyConsumableUseAnimationPatch,       restoreConsumableUseAnimationPatch      },
    RuntimeModule{enableConsumableEquipmentQuery,         disableConsumableEquipmentQuery         },
#endif
    RuntimeModule{registerCompostableHooks,               unregisterCompostableHooks              },
    RuntimeModule{registerConsumableFoxHooks,             unregisterConsumableFoxHooks            },
    RuntimeModule{registerFoxPickupHooks,                 unregisterFoxPickupHooks                },
    RuntimeModule{registerConsumableFeedHook,             unregisterConsumableFeedHook            },
    RuntimeModule{registerNativeFoodUseHook,              unregisterNativeFoodUseHook             },
    RuntimeModule{registerFeedingHook,                    unregisterFeedingHook                   },
    RuntimeModule{enableCookingFuelRuntime,               disableCookingFuelRuntime               },
    RuntimeModule{registerArmorStandSwapHook,             unregisterArmorStandSwapHook            },
    RuntimeModule{registerSaddleChangedHook,              unregisterSaddleChangedHook             },
    RuntimeModule{registerWearableHook,                   unregisterWearableHook                  },
    RuntimeModule{registerArmorDamageHook,                unregisterArmorDamageHook               },
    RuntimeModule{registerBlockActorDataHooks,            unregisterBlockActorDataHooks           },
    RuntimeModule{registerBlockPlacementHook,             unregisterBlockPlacementHook            },
    RuntimeModule{registerInstrumentUseHook,              unregisterInstrumentUseHook             },
    RuntimeModule{registerCooldownCategoryHooks,          unregisterCooldownCategoryHooks         },
#ifdef LL_PLAT_C
    RuntimeModule{registerClientUseCooldownHooks,         unregisterClientUseCooldownHooks        },
#endif
    RuntimeModule{registerLodestoneLinkHook,              unregisterLodestoneLinkHook             },
    RuntimeModule{registerEquipmentValidationHooks,       unregisterEquipmentValidationHooks      },
    RuntimeModule{registerProjectileHooks,                unregisterProjectileHooks               },
    RuntimeModule{registerSpawnHooks,                     unregisterSpawnHooks                    },
    RuntimeModule{registerArmorStandPlacementHook,        unregisterArmorStandPlacementHook       },
    RuntimeModule{registerSpawnEggHooks,                  unregisterSpawnEggHooks                 },
    RuntimeModule{registerFireworksHooks,                 unregisterFireworksHooks                },
    RuntimeModule{registerFireworkExplosionHook,          unregisterFireworkExplosionHook         },
    RuntimeModule{registerDispenseHooks,                  unregisterDispenseHooks                 },
    RuntimeModule{registerMaxDamageHooks,                 unregisterMaxDamageHooks                },
    RuntimeModule{registerPredictiveSoundHook,            unregisterPredictiveSoundHook           },
    RuntimeModule{enableKineticWeaponRuntime,             disableKineticWeaponRuntime             },
    RuntimeModule{enableDyeRuntime,                       disableDyeRuntime                       },
    RuntimeModule{enableInteractAnimationRuntime,         disableInteractAnimationRuntime         },
    RuntimeModule{enableInteractSwingNetwork,             disableInteractSwingNetwork             },
#ifdef LL_PLAT_C
    RuntimeModule{applyFirstPersonSwingPatch,             restoreFirstPersonSwingPatch            },
#endif
    RuntimeModule{enableEnchantableRuntime,               disableEnchantableRuntime               },
    RuntimeModule{enableJukeboxPlayableRuntime,           disableJukeboxPlayableRuntime           },
    RuntimeModule{registerGliderHook,                     unregisterGliderHook                    },
    RuntimeModule{registerTransferContextHooks,           unregisterTransferContextHooks          },
#ifdef LL_PLAT_C
    RuntimeModule{registerContainerTransferHooks,         unregisterContainerTransferHooks        },
    RuntimeModule{registerSparseEquipmentHooks,           unregisterSparseEquipmentHooks          },
    RuntimeModule{registerSparseCapacityHook,             unregisterSparseCapacityHook            },
    RuntimeModule{registerItemGroupHook,                  unregisterItemGroupHook                 },
#endif
    RuntimeModule{registerMaxStackContainerHooks,         unregisterMaxStackContainerHooks        },
    RuntimeModule{registerMaxStackItemHooks,              unregisterMaxStackItemHooks             },
    RuntimeModule{registerMaxStackValidationHooks,        unregisterMaxStackValidationHooks       },
    RuntimeModule{registerLegacyTransactionHooks,         unregisterLegacyTransactionHooks        },
    RuntimeModule{registerStackCreationHook,              unregisterStackCreationHook             },
    RuntimeModule{enableMaxStackSizeRuntime,              disableMaxStackSizeRuntime              },
};
std::size_t sEnabledModules = 0;
#ifdef LL_PLAT_C
bool sPrepared = false;
#endif

} // namespace

ll::Expected<> RuntimeManager::prepare() {
#ifdef LL_PLAT_C
    if (sPrepared) return {};
    // Molang can initialize before the mod's enable callback.
    if (auto result = registerMolangInitializationHook(); !result) return result;
    sPrepared = true;
#endif
    return {};
}

ll::Expected<> RuntimeManager::init() {
    if (auto result = prepare(); !result) return result;
    while (sEnabledModules < kModules.size()) {
        auto result = kModules[sEnabledModules].mEnable();
        if (!result) {
            disable();
            return result;
        }

        ++sEnabledModules;
    }

    return {};
}

ll::Expected<> RuntimeManager::disable() {
    while (sEnabledModules > 0) {
        kModules[--sEnabledModules].mDisable();
    }

#ifdef LL_PLAT_C
    if (sPrepared) {
        unregisterMolangInitializationHook();
        sPrepared = false;
    }
#endif
    return {};
}

} // namespace companion
