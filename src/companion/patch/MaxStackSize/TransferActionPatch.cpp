#include "companion/patch/MaxStackSize/TransferActionPatch.h"

#include <ll/api/memory/Signature.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <cstdint>
#include <windows.h>

namespace companion {

namespace {

uint8_t* sTransferActionPatchAddr = nullptr;
uint8_t  sOriginalByte1           = 0;
uint8_t  sOriginalByte6           = 0;
bool     sIsTransferActionPatched = false;

} // namespace

ll::Expected<> applyTransferActionPatch() {
    using namespace ll::memory_literals;

    if (sIsTransferActionPatched) {
        return {};
    }

    // Pattern in ItemStackRequestActionTransferBase::_read:
    // 04 BF 41 B6 01 3C BF 0F 87
    // add al, -65; mov r14b, 1; cmp al, -65; ja error
    void* checkAddr = "04 BF 41 B6 01 3C BF 0F 87"_sig.resolve();
    if (!checkAddr) {
        return ll::makeStringError("Transfer action amount validation signature not found; stacks above 64 are unsafe");
    }

    auto* bytes = reinterpret_cast<uint8_t*>(checkAddr);

    DWORD oldProtect = 0;
    if (!VirtualProtect(bytes, 9, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return ll::makeStringError("VirtualProtect failed when patching transfer action validation");
    }

    sOriginalByte1           = bytes[1]; // 0xBF (-65)
    sOriginalByte6           = bytes[6]; // 0xBF (-65)
    sTransferActionPatchAddr = bytes;

    bytes[1] = 0x9C; // -100 (allows 1..99)
    bytes[6] = 0x9C;

    VirtualProtect(bytes, 9, oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), bytes, 9);

    sIsTransferActionPatched = true;
    return {};
}

void restoreTransferActionPatch() {
    if (!sIsTransferActionPatched || !sTransferActionPatchAddr) {
        return;
    }

    DWORD oldProtect = 0;
    if (VirtualProtect(sTransferActionPatchAddr, 9, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        sTransferActionPatchAddr[1] = sOriginalByte1;
        sTransferActionPatchAddr[6] = sOriginalByte6;

        VirtualProtect(sTransferActionPatchAddr, 9, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), sTransferActionPatchAddr, 9);
    }

    sIsTransferActionPatched = false;
}

} // namespace companion
