#pragma once

#include <bit>
#include <type_traits>

namespace companion {

// For an MSVC x64 member pointer with no this-adjustment, the representation
// is the entry address. Use the member-pointer ABI for hidden return storage.
template <class Member>
Member nativeMember(void* entry) {
    static_assert(std::is_member_function_pointer_v<Member> && sizeof(Member) == sizeof(entry));
    return std::bit_cast<Member>(entry);
}

} // namespace companion
