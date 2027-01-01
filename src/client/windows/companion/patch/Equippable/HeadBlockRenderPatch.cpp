#include "companion/patch/Equippable/HeadBlockRenderPatch.h"

#include <ll/api/memory/Signature.h>
#include <ll/api/thread/GlobalThreadPauser.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>

namespace companion {

static int32_t* sSkullExitDispPtr = nullptr;
static int32_t  sOriginalDisp     = 0;
static bool     sIsPatched        = false;

// clang-format off
// Patch for DataDrivenRenderer_tempComponent_HumanoidAdditionalRendering::_renderHeadGear
ll::Expected<> applyHeadBlockRenderPatch() {
    using namespace ll::memory_literals;

    // Resolve pumpkin jump to determine blockRenderEntry address
    void* pumpkinJump = "0F 84 ?? ?? ?? ?? 49 8B 44 24 68 48 8B 80 40 02 00 00 0F B6 88 14 01 00 00 48 31 D1 49 0F AF C9"_sig.resolve();
    if (!pumpkinJump) {
        return ll::makeStringError("Failed to find pumpkin jump signature in _renderHeadGear");
    }

    auto const* pJump       = reinterpret_cast<char const*>(pumpkinJump);
    auto const  pumpkinDisp = *reinterpret_cast<int32_t const*>(pJump + 2);

    char* blockRenderEntry = const_cast<char*>(pJump + 6 + pumpkinDisp);

    // Resolve skull exit jump
    void* skullExitJump = "0F 84 ?? ?? ?? ?? 48 8B 03 48 8B 80 48 01 00 00 48 89 D9 FF 15 ?? ?? ?? ?? 90 84 C0 0F 84 ?? ?? ?? ?? 48 8B 4B 10 8B 43 18 48 8B 51 48 4C 8B 41 50"_sig.resolve();
    if (!skullExitJump) {
        return ll::makeStringError("Failed to find skull exit jump signature in _renderHeadGear");
    }

    auto* pExitJump = reinterpret_cast<char*>(skullExitJump);

    sSkullExitDispPtr = reinterpret_cast<int32_t*>(pExitJump + 2);
    sOriginalDisp     = *sSkullExitDispPtr;

    // Compute new displacement from (pExitJump + 6) to blockRenderEntry
    auto const newDisp = static_cast<int32_t>(blockRenderEntry - (pExitJump + 6));

    {
        ll::thread::GlobalThreadPauser pauser;

        DWORD oldProtect = 0;
        if (!VirtualProtect(sSkullExitDispPtr, sizeof(int32_t), PAGE_EXECUTE_READWRITE, &oldProtect)) {
            return ll::makeStringError("VirtualProtect failed when patching _renderHeadGear");
        }

        *sSkullExitDispPtr = newDisp;

        VirtualProtect(sSkullExitDispPtr, sizeof(int32_t), oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), sSkullExitDispPtr, sizeof(int32_t));
    }

    sIsPatched = true;
    return {};
}
// clang-format on

void restoreHeadBlockRenderPatch() {
    if (!sIsPatched || !sSkullExitDispPtr) {
        return;
    }

    {
        ll::thread::GlobalThreadPauser pauser;

        DWORD oldProtect = 0;
        if (VirtualProtect(sSkullExitDispPtr, sizeof(int32_t), PAGE_EXECUTE_READWRITE, &oldProtect)) {
            *sSkullExitDispPtr = sOriginalDisp;

            VirtualProtect(sSkullExitDispPtr, sizeof(int32_t), oldProtect, &oldProtect);
            FlushInstructionCache(GetCurrentProcess(), sSkullExitDispPtr, sizeof(int32_t));
        }
    }

    sIsPatched = false;
}

} // namespace companion
