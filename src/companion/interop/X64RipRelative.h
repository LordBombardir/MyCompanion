#pragma once

#include <cstdint>
#include <cstring>

namespace companion {

// mov/lea r64,[rip+disp32] with a REX prefix and no immediate operand.
inline std::uintptr_t ripRelativeAddress(void const* instruction) {
    auto const*  bytes = static_cast<unsigned char const*>(instruction);
    std::int32_t displacement;
    std::memcpy(&displacement, bytes + 3, sizeof(displacement));
    return reinterpret_cast<std::uintptr_t>(bytes + 7) + displacement;
}

} // namespace companion
