#include "companion/patch/Enchantable/EnchantabilityReadPatch.h"

#include "companion/component/behavior/Enchantable/EnchantableContext.h"

#include <ll/api/memory/Signature.h>
#include <ll/api/thread/GlobalThreadPauser.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <array>
#include <cstdint>
#include <cstring>

namespace companion {

static constexpr std::size_t EnchantabilityReadSize = 16;

struct EnchantabilityRead {
    unsigned char*                                    mAddress = nullptr;
    std::array<unsigned char, EnchantabilityReadSize> mOriginal{};
    std::array<unsigned char, EnchantabilityReadSize> mReplacement{};
};

static std::array<EnchantabilityRead, 3> sReads;
static bool                              sPatched = false;

static bool writeReads(bool install) {
    ll::thread::GlobalThreadPauser const paused;
    std::array<DWORD, sReads.size()>     protection{};

    std::size_t count = 0;
    for (; count < sReads.size(); ++count) {
        if (!VirtualProtect(
                sReads[count].mAddress,
                EnchantabilityReadSize,
                PAGE_EXECUTE_READWRITE,
                &protection[count]
            )) {
            break;
        }
    }

    bool const ready = count == sReads.size();
    if (ready) {
        for (auto const& read : sReads) {
            auto const& bytes = install ? read.mReplacement : read.mOriginal;

            std::memcpy(read.mAddress, bytes.data(), bytes.size());
            FlushInstructionCache(GetCurrentProcess(), read.mAddress, EnchantabilityReadSize);
        }
    }

    while (count) {
        --count;

        DWORD ignored = 0;
        VirtualProtect(sReads[count].mAddress, EnchantabilityReadSize, protection[count], &ignored);
    }

    return ready;
}

ll::Expected<> applyEnchantabilityReadPatch() {
    if (sPatched) return {};
    using namespace ll::memory_literals;

    // Replace the whole virtual call. The default getter is folded into other functions.
    std::array const addresses{
        static_cast<unsigned char*>(
            "48 8B 01 48 8B 80 C8 01 00 00 FF 15 ?? ?? ?? ?? 90 85 C0 0F 8E ?? ?? ?? ?? 48 8B 4E 30"_sig.resolve()
        ),
        static_cast<unsigned char*>(
            "48 8B 01 48 8B 80 C8 01 00 00 FF 15 ?? ?? ?? ?? 90 85 C0 4C 8B 7D F8"_sig.resolve()
        ),
        static_cast<unsigned char*>(
            "48 8B 80 C8 01 00 00 48 89 D9 FF 15 ?? ?? ?? ?? 90 89 C7 03 BD B0 00 00 00"_sig.resolve()
        ),
    };

    for (std::size_t i = 0; i < addresses.size(); ++i) {
        if (!addresses[i]) {
            return ll::makeStringError("Enchantability read signature not found");
        }

        for (std::size_t j = 0; j < i; ++j) {
            auto const a = reinterpret_cast<std::uintptr_t>(addresses[i]);
            auto const b = reinterpret_cast<std::uintptr_t>(addresses[j]);

            if ((a > b ? a - b : b - a) < EnchantabilityReadSize) {
                return ll::makeStringError("Overlapping enchantability reads");
            }
        }
    }

    for (std::size_t i = 0; i < sReads.size(); ++i) {
        auto& read    = sReads[i];
        read.mAddress = addresses[i];

        std::memcpy(read.mOriginal.data(), read.mAddress, EnchantabilityReadSize);
        read.mReplacement.fill(0x90);

        // The picker originally sets RCX from RBX. Other sites already have the
        // Item* in RCX. Reuse the native call's alignment, shadow space and unwind.
        std::size_t cursor = 0;
        if (i == 2) {
            read.mReplacement[0] = 0x48;
            read.mReplacement[1] = 0x89;
            read.mReplacement[2] = 0xD9; // mov rcx,rbx

            cursor = 3;
        }

        read.mReplacement[cursor++] = 0x48;
        read.mReplacement[cursor++] = 0xB8; // mov rax,imm64

        auto const destination = reinterpret_cast<std::uintptr_t>(&readStackEnchantability);

        std::memcpy(read.mReplacement.data() + cursor, &destination, sizeof(destination));
        cursor += sizeof(destination);

        read.mReplacement[cursor++] = 0xFF;
        read.mReplacement[cursor]   = 0xD0; // call rax
    }

    if (!writeReads(true)) {
        sReads = {};
        return ll::makeStringError("Cannot protect enchantability read sites");
    }

    sPatched = true;
    return {};
}

void restoreEnchantabilityReadPatch() {
    if (!sPatched || !writeReads(false)) return;

    sPatched = false;
    sReads   = {};
}

} // namespace companion
