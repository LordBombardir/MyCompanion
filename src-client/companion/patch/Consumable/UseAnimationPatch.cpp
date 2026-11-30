#include "companion/patch/Consumable/UseAnimationPatch.h"

#include "companion/component/behavior/Consumable/ConsumableRenderContext.h"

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

extern "C" void companionConsumableTestAnimation();
extern "C" void companionConsumableLoadAnimation();

namespace companion {

namespace {

constexpr std::array<std::size_t, 2> kReadSizes{8, 7};
constexpr std::size_t kRelayStride     = 16;
constexpr std::size_t kRelayPageSize   = 4096;

struct AnimationRead {
    unsigned char*                              mAddress = nullptr;
    std::size_t                                 mSize    = 0;
    std::array<unsigned char, kReadSizes[0]>      mOriginal;
    std::array<unsigned char, kReadSizes[0]>      mReplacement;
};

std::array<AnimationRead, 2> sReads;
void*                        sRelayPage = nullptr;
bool                         sPatched   = false;

void* allocateNear(std::uintptr_t target) {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);

    auto const granularity = static_cast<std::uintptr_t>(info.dwAllocationGranularity);
    auto const aligned     = target & ~(granularity - 1);
    auto const limit       = static_cast<std::uintptr_t>(std::numeric_limits<std::int32_t>::max()) - granularity;

    for (std::uintptr_t distance = 0; distance < limit; distance += granularity) {
        for (bool below : {false, true}) {
            if (below && distance > aligned) continue;

            auto const candidate = below ? aligned - distance : aligned + distance;

            MEMORY_BASIC_INFORMATION region{};
            if (!VirtualQuery(reinterpret_cast<void*>(candidate), &region, sizeof(region)) || region.State != MEM_FREE
                || region.RegionSize < kRelayPageSize)
                continue;

            if (auto* page = VirtualAlloc(
                    reinterpret_cast<void*>(candidate),
                    kRelayPageSize,
                    MEM_COMMIT | MEM_RESERVE,
                    PAGE_READWRITE
                ))
                return page;
        }
    }

    return nullptr;
}

bool writeInstructions(bool install) {
    auto const size = reinterpret_cast<std::uintptr_t>(sReads[1].mAddress)
                    - reinterpret_cast<std::uintptr_t>(sReads[0].mAddress) + sReads[1].mSize;

    DWORD previous = 0;
    // The render lock guarantees no adapter/relay is active. Pause other threads
    // while changing the instruction bytes and page protection.
    ll::thread::GlobalThreadPauser const paused;
    if (!VirtualProtect(sReads[0].mAddress, size, PAGE_EXECUTE_READWRITE, &previous)) return false;

    for (auto const& read : sReads) {
        auto const& bytes = install ? read.mReplacement : read.mOriginal;
        std::memcpy(read.mAddress, bytes.data(), read.mSize);
    }

    FlushInstructionCache(GetCurrentProcess(), sReads[0].mAddress, size);

    DWORD ignored = 0;

    VirtualProtect(sReads[0].mAddress, size, previous, &ignored);
    return true;
}

} // namespace

ll::Expected<> applyConsumableUseAnimationPatch() {
    if (sPatched) return {};
    using namespace ll::memory_literals;

    // Client 26.60.5, renderFirstPerson: 0x532EDDC (xorps/cmp),
    // 0x532EEF3 (movzx/lea). Both windows replace whole instructions.
    auto* test = static_cast<unsigned char*>(
        "45 0F 57 D2 80 78 36 00 75 ?? 45 0F 57 D2 48 8B 85 08 01 00 00 80 B8 5D 04 00 00 01"_sig.resolve()
    );
    auto* load = static_cast<unsigned char*>(
        "0F B6 71 36 8D 46 FF 83 F8 0B 0F 87 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 63 04 82"_sig.resolve()
    );

    auto const testAddress = reinterpret_cast<std::uintptr_t>(test);
    auto const loadAddress = reinterpret_cast<std::uintptr_t>(load);

    if (!test || !load || loadAddress < testAddress + kReadSizes[0] || loadAddress - testAddress >= kRelayPageSize) {
        return ll::makeStringError("Consumable first-person animation read signatures not found");
    }

    auto const rendering = ConsumableRenderContext::lockRendering();

    auto* page = static_cast<unsigned char*>(allocateNear(reinterpret_cast<std::uintptr_t>(test)));
    if (!page) {
        return ll::makeStringError("Cannot allocate near relays for consumable animation");
    }

    std::array const addresses{test, load};
    std::array const adapters{&companionConsumableTestAnimation, &companionConsumableLoadAnimation};
    for (std::size_t i = 0; i < sReads.size(); ++i) {
        auto* relay = page + i * kRelayStride;

        // RIP-relative absolute jump changes no registers or stack. It is a
        // leaf relay; SEH unwind information belongs to the image's adapters.
        std::array<unsigned char, 6> const jump{0xFF, 0x25, 0, 0, 0, 0};
        std::memcpy(relay, jump.data(), jump.size());

        auto const destination = reinterpret_cast<std::uintptr_t>(adapters[i]);
        std::memcpy(relay + jump.size(), &destination, sizeof(destination));

        auto& read    = sReads[i];
        read.mAddress = addresses[i];
        read.mSize    = kReadSizes[i];

        std::memcpy(read.mOriginal.data(), read.mAddress, read.mSize);
        read.mReplacement = {0xE8, 0, 0, 0, 0, 0x90, 0x90, 0x90};

        auto const distance =
            reinterpret_cast<std::intptr_t>(relay) - (reinterpret_cast<std::intptr_t>(read.mAddress) + 5);
        if (distance < std::numeric_limits<std::int32_t>::min()
            || distance > std::numeric_limits<std::int32_t>::max()) {
            VirtualFree(page, 0, MEM_RELEASE);

            sReads = {};
            return ll::makeStringError("Consumable animation relay is outside rel32 range");
        }

        auto const displacement = static_cast<std::int32_t>(distance);
        std::memcpy(read.mReplacement.data() + 1, &displacement, sizeof(displacement));
    }

    DWORD previous = 0;
    if (!VirtualProtect(page, kRelayPageSize, PAGE_EXECUTE_READ, &previous)) {
        VirtualFree(page, 0, MEM_RELEASE);

        sReads = {};
        return ll::makeStringError("Cannot protect consumable animation relays");
    }

    FlushInstructionCache(GetCurrentProcess(), page, kRelayPageSize);
    if (!writeInstructions(true)) {
        VirtualFree(page, 0, MEM_RELEASE);

        sReads = {};
        return ll::makeStringError("Cannot patch consumable animation reads");
    }

    sRelayPage = page;

    sPatched = true;
    return {};
}

void restoreConsumableUseAnimationPatch() {
    if (!sPatched) return;

    auto const rendering = ConsumableRenderContext::lockRendering();
    if (!writeInstructions(false)) return;

    VirtualFree(sRelayPage, 0, MEM_RELEASE);

    sRelayPage = nullptr;
    sReads     = {};
    sPatched   = false;
}

} // namespace companion
