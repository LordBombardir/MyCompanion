#pragma once

#include "companion/runtime/SignatureHooks.h"

namespace companion {

ll::Expected<> enableTooltipRuntime();
void           disableTooltipRuntime();

std::span<SignatureHook const> attributeTooltipHooks();
std::span<SignatureHook const> blockTooltipHooks();
std::span<SignatureHook const> itemTooltipHooks();
std::span<SignatureHook const> sharedTooltipHooks();
std::span<SignatureHook const> recordTooltipHooks();
std::span<SignatureHook const> instrumentTooltipHooks();

} // namespace companion
