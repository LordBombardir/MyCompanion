#pragma once

#include <ll/api/base/Macro.h>

#include <cstdint>

#ifndef MYCOMPANION_API
#ifdef MYCOMPANION_EXPORT
#define MYCOMPANION_API LL_SHARED_EXPORT
#else
#define MYCOMPANION_API LL_SHARED_IMPORT
#endif
#endif

#ifndef MYCOMPANION_NDAPI
#define MYCOMPANION_NDAPI [[nodiscard]] MYCOMPANION_API
#endif

namespace companion::api {

inline constexpr std::uint32_t ApiVersion = 1;

} // namespace companion::api
