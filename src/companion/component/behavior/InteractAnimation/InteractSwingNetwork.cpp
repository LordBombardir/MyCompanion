#include "companion/component/behavior/InteractAnimation/InteractSwingNetwork.h"

#include "companion/component/behavior/InteractAnimation/ServerInteractSwingSession.h"

#ifdef LL_PLAT_C
#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"
#endif

namespace companion {

ll::Expected<> enableInteractSwingNetwork() {
    ServerInteractSwingSession::getInstance().setEnabled(true);
#ifdef LL_PLAT_C
    ClientInteractSwingSession::getInstance().setEnabled(true);
#endif
    return {};
}

void disableInteractSwingNetwork() {
#ifdef LL_PLAT_C
    ClientInteractSwingSession::getInstance().setEnabled(false);
#endif
    ServerInteractSwingSession::getInstance().setEnabled(false);
}

} // namespace companion
