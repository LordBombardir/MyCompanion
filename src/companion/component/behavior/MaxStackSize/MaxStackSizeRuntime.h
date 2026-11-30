#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> enableMaxStackSizeRuntime();
void           disableMaxStackSizeRuntime();
ll::Expected<> registerMaxStackContainerHooks();
void           unregisterMaxStackContainerHooks();
ll::Expected<> registerMaxStackItemHooks();
void           unregisterMaxStackItemHooks();
ll::Expected<> registerMaxStackValidationHooks();
void           unregisterMaxStackValidationHooks();
ll::Expected<> registerLegacyTransactionHooks();
void           unregisterLegacyTransactionHooks();
ll::Expected<> registerStackCreationHook();
void           unregisterStackCreationHook();
#ifdef LL_PLAT_C
ll::Expected<> registerItemGroupHook();
void           unregisterItemGroupHook();
#endif

} // namespace companion
