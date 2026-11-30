#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerSparseEquipmentHooks();
void           unregisterSparseEquipmentHooks();
ll::Expected<> registerSparseCapacityHook();
void           unregisterSparseCapacityHook();

ll::Expected<> registerContainerTransferHooks();
void           unregisterContainerTransferHooks();

} // namespace companion
