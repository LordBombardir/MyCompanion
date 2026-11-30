#include "companion/patch/InteractAnimation/FirstPersonSwingPatch.h"

#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"

#include <ll/api/memory/Signature.h>
#include <ll/api/thread/GlobalThreadPauser.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

extern "C" void companionInteractSwing();

namespace companion {

namespace {

constexpr std::size_t                                 kInstructionSize = 10;
constexpr std::size_t                                 kPageSize        = 4096;
constexpr std::array<unsigned char, kInstructionSize> kOriginal{
    0xF3, 0x44, 0x0F, 0x59, 0xD6, 0xF3, 0x44, 0x0F, 0x58, 0xD1
};

unsigned char*                              sAddress = nullptr;
void*                                       sRelay   = nullptr;
std::array<unsigned char, kInstructionSize> sReplacement{};

void* allocateNear(std::uintptr_t target) {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);

    auto const granularity = static_cast<std::uintptr_t>(info.dwAllocationGranularity);
    auto const aligned     = target & ~(granularity - 1);
    auto const limit       = static_cast<std::uintptr_t>(std::numeric_limits<std::int32_t>::max()) - granularity;

    for (std::uintptr_t distance = 0; distance < limit; distance += granularity) {
        for (bool below : {false, true}) {
            if (below && distance > aligned) continue;
            if (!below && distance > std::numeric_limits<std::uintptr_t>::max() - aligned) continue;

            auto const candidate = below ? aligned - distance : aligned + distance;

            MEMORY_BASIC_INFORMATION region{};
            if (!VirtualQuery(reinterpret_cast<void*>(candidate), &region, sizeof(region)) || region.State != MEM_FREE
                || region.RegionSize < kPageSize)
                continue;

            if (auto* page = VirtualAlloc(
                    reinterpret_cast<void*>(candidate),
                    kPageSize,
                    MEM_COMMIT | MEM_RESERVE,
                    PAGE_READWRITE
                ))
                return page;
        }
    }

    return nullptr;
}

bool writeInstructions(unsigned char* address, std::array<unsigned char, kInstructionSize> const& bytes) {
    ll::thread::GlobalThreadPauser const paused;

    DWORD previous = 0;
    if (!VirtualProtect(address, bytes.size(), PAGE_EXECUTE_READWRITE, &previous)) return false;

    std::memcpy(address, bytes.data(), bytes.size());
    FlushInstructionCache(GetCurrentProcess(), address, bytes.size());

    DWORD ignored = 0;

    VirtualProtect(address, bytes.size(), previous, &ignored);
    return true;
}

} // namespace

ll::Expected<> applyFirstPersonSwingPatch() {
    auto const rendering = InteractRenderContext::lockRendering();

    if (sAddress) {
        if (std::memcmp(sAddress, sReplacement.data(), sReplacement.size()) != 0) {
            return ll::makeStringError("First-person swing instructions changed after installation");
        }

        InteractRenderContext::setEnabled(true);
        return {};
    }

    using namespace ll::memory_literals;

    // Client 26.60.5, renderFirstPerson [0x532EE43,0x532EE4D): two scalar
    // instructions. The adjacent native branch targets the end of this window.
    auto* address = static_cast<unsigned char*>(
        "F3 44 0F 59 D6 F3 44 0F 58 D1 0F 57 C0 44 0F 2E D0 72 ?? 0F 57 C0 F3 41 0F 51 C2"_sig.resolve()
    );
    if (!address || std::memcmp(address, kOriginal.data(), kOriginal.size()) != 0) {
        return ll::makeStringError("First-person swing interpolation signature not found");
    }

    auto* relay = static_cast<unsigned char*>(allocateNear(reinterpret_cast<std::uintptr_t>(address)));
    if (!relay) {
        return ll::makeStringError("Cannot allocate first-person swing relay");
    }

    std::array<unsigned char, 6> const jump{0xFF, 0x25, 0, 0, 0, 0};
    std::memcpy(relay, jump.data(), jump.size());

    auto const destination = reinterpret_cast<std::uintptr_t>(&companionInteractSwing);
    std::memcpy(relay + jump.size(), &destination, sizeof(destination));

    auto const distance = reinterpret_cast<std::intptr_t>(relay) - (reinterpret_cast<std::intptr_t>(address) + 5);
    if (distance < std::numeric_limits<std::int32_t>::min() || distance > std::numeric_limits<std::int32_t>::max()) {
        VirtualFree(relay, 0, MEM_RELEASE);
        return ll::makeStringError("First-person swing relay is outside rel32 range");
    }

    std::array<unsigned char, kInstructionSize> replacement{0xE8, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90};

    auto const displacement = static_cast<std::int32_t>(distance);
    std::memcpy(replacement.data() + 1, &displacement, sizeof(displacement));

    DWORD previous = 0;
    if (!VirtualProtect(relay, kPageSize, PAGE_EXECUTE_READ, &previous)) {
        VirtualFree(relay, 0, MEM_RELEASE);
        return ll::makeStringError("Cannot protect first-person swing relay");
    }

    FlushInstructionCache(GetCurrentProcess(), relay, kPageSize);
    if (!writeInstructions(address, replacement)) {
        VirtualFree(relay, 0, MEM_RELEASE);
        return ll::makeStringError("Cannot patch first-person swing interpolation");
    }

    sAddress     = address;
    sRelay       = relay;
    sReplacement = replacement;

    InteractRenderContext::setEnabled(true);
    return {};
}

void restoreFirstPersonSwingPatch() {
    InteractRenderContext::setEnabled(false);

    auto const rendering = InteractRenderContext::lockRendering();
    if (!sAddress || !writeInstructions(sAddress, kOriginal)) return;

    VirtualFree(sRelay, 0, MEM_RELEASE);

    sAddress     = nullptr;
    sRelay       = nullptr;
    sReplacement = {};
}

} // namespace companion
