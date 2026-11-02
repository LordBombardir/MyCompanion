#include "companion/component/behavior/Consumable/ConsumableUseNetwork.h"
#include "companion/component/behavior/Consumable/ServerConsumableUseSession.h"

#ifdef LL_PLAT_C
#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"
#endif

namespace companion {

ll::Expected<> enableConsumableUseNetwork() {
    ServerConsumableUseSession::getInstance().setEnabled(true);
#ifdef LL_PLAT_C
    ClientConsumableUseSession::getInstance().setEnabled(true);
#endif
    return {};
}

void disableConsumableUseNetwork() {
#ifdef LL_PLAT_C
    ClientConsumableUseSession::getInstance().setEnabled(false);
#endif
    ServerConsumableUseSession::getInstance().setEnabled(false);
}

} // namespace companion
