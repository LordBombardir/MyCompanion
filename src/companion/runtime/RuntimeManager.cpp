#include "companion/runtime/RuntimeManager.h"
#include "companion/component/behavior/Consumable/ConsumableUseNetwork.h"
#include "companion/network/sound/RangedSoundPackets.h"

#include "companion/component/behavior/Dye/DyeRuntime.h"
#include "companion/component/behavior/Enchantable/EnchantableRuntime.h"
#include "companion/component/behavior/Glider/GliderHooks.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingNetwork.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"

#ifdef LL_PLAT_C
#include "companion/component/behavior/Consumable/ConsumableEquipmentQuery.h"
#include "companion/component/behavior/CustomModelData/CustomModelDataRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"
#include "companion/integration/render/DisplayedItemHooks.h"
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
    RuntimeModule{enableProfileRuntime,             disableProfileRuntime             },
    RuntimeModule{enableRangedSoundNetwork,         disableRangedSoundNetwork         },
    RuntimeModule{enableConsumableUseNetwork,       disableConsumableUseNetwork       },
#ifdef LL_PLAT_C
    RuntimeModule{enableCustomModelDataRuntime,     disableCustomModelDataRuntime     },
    RuntimeModule{applyItemModelDroppedPatch,       restoreItemModelDroppedPatch      },
    RuntimeModule{enableLodestoneCompassRuntime,    disableLodestoneCompassRuntime    },
    RuntimeModule{registerDisplayedItemHooks,       unregisterDisplayedItemHooks      },
    RuntimeModule{enableTooltipRuntime,             disableTooltipRuntime             },
    RuntimeModule{applyConsumableUseAnimationPatch, restoreConsumableUseAnimationPatch},
    RuntimeModule{enableConsumableEquipmentQuery,   disableConsumableEquipmentQuery   },
#endif
    RuntimeModule{enableKineticWeaponRuntime,       disableKineticWeaponRuntime       },
    RuntimeModule{enableDyeRuntime,                 disableDyeRuntime                 },
    RuntimeModule{enableInteractAnimationRuntime,   disableInteractAnimationRuntime   },
    RuntimeModule{enableInteractSwingNetwork,       disableInteractSwingNetwork       },
#ifdef LL_PLAT_C
    RuntimeModule{applyFirstPersonSwingPatch,       restoreFirstPersonSwingPatch      },
#endif
    RuntimeModule{enableEnchantableRuntime,         disableEnchantableRuntime         },
    RuntimeModule{enableJukeboxPlayableRuntime,     disableJukeboxPlayableRuntime     },
    RuntimeModule{registerGliderHook,               unregisterGliderHook              },
    RuntimeModule{enableMaxStackSizeRuntime,        disableMaxStackSizeRuntime        },
};
std::size_t sEnabledModules = 0;

} // namespace

ll::Expected<> RuntimeManager::init() {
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

    return {};
}

} // namespace companion
