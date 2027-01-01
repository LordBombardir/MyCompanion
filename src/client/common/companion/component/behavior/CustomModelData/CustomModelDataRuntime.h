#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerMolangInitializationHook();
void           unregisterMolangInitializationHook();

ll::Expected<> enableCustomModelDataRuntime();
void           disableCustomModelDataRuntime();

// Called after successful native Molang query initialization, when its globals are alive.
ll::Expected<> onMolangQueriesInitialized();

} // namespace companion
