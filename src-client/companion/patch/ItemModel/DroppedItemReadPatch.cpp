#include "companion/patch/ItemModel/DroppedItemReadPatch.h"

#include "companion/component/behavior/ItemModel/ItemModelDroppedContext.h"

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

extern "C" void companionDroppedRenderStack();
extern "C" void companionDroppedGroupStack();

namespace companion {

namespace {

constexpr std::size_t kReadSize      = 7;
constexpr std::size_t kRelayStride   = 16;
constexpr std::size_t kRelayPageSize = 4096;

struct DroppedItemRead {
    unsigned char*                       mAddress = nullptr;
    std::array<unsigned char, kReadSize> mOriginal{};
    std::array<unsigned char, kReadSize> mReplacement{};
};

std::array<DroppedItemRead, 7> sReads;
void*                          sRelayPage = nullptr;
bool                           sPatched   = false;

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

bool writeReads(bool install) {
    ll::thread::GlobalThreadPauser const paused;

    std::array<DWORD, sReads.size()> protection{};
    std::size_t                      count = 0;
    for (; count < sReads.size(); ++count) {
        if (!VirtualProtect(sReads[count].mAddress, kReadSize, PAGE_EXECUTE_READWRITE, &protection[count])) {
            break;
        }
    }

    bool const ready = count == sReads.size();
    if (ready) {
        for (auto const& read : sReads) {
            auto const& bytes = install ? read.mReplacement : read.mOriginal;

            std::memcpy(read.mAddress, bytes.data(), bytes.size());
            FlushInstructionCache(GetCurrentProcess(), read.mAddress, kReadSize);
        }
    }

    while (count) {
        --count;

        DWORD ignored = 0;
        VirtualProtect(sReads[count].mAddress, kReadSize, protection[count], &ignored);
    }

    return ready;
}

} // namespace

ll::Expected<> applyItemModelDroppedPatch() {
    if (sPatched) return {};

    using namespace ll::memory_literals;
    // Client26.51.1: two whole stack-address LEAs, followed by five inline
    // Item* reads in ItemRenderer::render. All branches use the same view,
    // including native block/banner/shield/pot and ordinary item groups.
    std::array const addresses{
        "4C 8D B6 B0 03 00 00 4C 89 F1 E8 ?? ?? ?? ?? 84 C0"_sig.resolve(),    // 55AAA26
        "49 8D 80 B0 03 00 00 48 89 45 E0 44 89 C8 48 89 45 E8"_sig.resolve(), // 55AA4EA
        "48 8B 86 B8 03 00 00 48 85 C0 74 29 48 8B 08 48 85 C9"_sig.resolve(), // 55AAA4A
        "48 8B 86 B8 03 00 00 48 85 C0 74 08 4C 8B 28 EB 06"_sig.resolve(),    // 55AAA6E
        "48 8B 86 B8 03 00 00 48 85 C0 74 6C 48 8B 08 48 85 C9"_sig.resolve(), // 55AAF97
        "48 8B 86 B8 03 00 00 48 8B 08 48 8B 01 48 8B 40 30 FF 15 ?? ?? ?? ?? 48 8B 80 E0 00 00 00 48 3B 05 ?? ?? ?? ?? 74 8D"_sig
            .resolve(), // 55AAFBD
        "48 8B 86 B8 03 00 00 48 8B 08 48 8B 01 48 8B 40 30 FF 15 ?? ?? ?? ?? 48 8B 80 E0 00 00 00 48 3B 05 ?? ?? ?? ?? 0F 84 ?? ?? ?? ??"_sig
            .resolve(), // 55AAFE4
    };

    for (std::size_t i = 0; i < addresses.size(); ++i) {
        if (!addresses[i]) return ll::makeStringError("Dropped item model read signature not found");

        for (std::size_t j = 0; j < i; ++j) {
            auto const a = reinterpret_cast<std::uintptr_t>(addresses[i]);
            auto const b = reinterpret_cast<std::uintptr_t>(addresses[j]);

            if ((a > b ? a - b : b - a) < kReadSize) return ll::makeStringError("Overlapping dropped item model reads");
        }
    }

    auto const rendering = ItemModelDroppedContext::lockRendering();

    auto* page = static_cast<unsigned char*>(allocateNear(reinterpret_cast<std::uintptr_t>(addresses[0])));
    if (!page) {
        return ll::makeStringError("Cannot allocate dropped item model relays");
    }

    std::array const adapters{&companionDroppedRenderStack, &companionDroppedGroupStack};
    for (std::size_t i = 0; i < sReads.size(); ++i) {
        auto& read    = sReads[i];
        read.mAddress = static_cast<unsigned char*>(addresses[i]);

        std::memcpy(read.mOriginal.data(), read.mAddress, kReadSize);
        if (i >= adapters.size()) {
            // mov rax,[r14+8], where R14 is the selected ItemStack. Null/empty
            // and count guards still inspect the original, whose count matches.
            read.mReplacement = {0x49, 0x8B, 0x46, 0x08, 0x90, 0x90, 0x90};
            continue;
        }

        auto* relay = page + i * kRelayStride;

        std::array<unsigned char, 6> const jump{0xFF, 0x25, 0, 0, 0, 0};
        std::memcpy(relay, jump.data(), jump.size());

        auto const destination = reinterpret_cast<std::uintptr_t>(adapters[i]);
        std::memcpy(relay + jump.size(), &destination, sizeof(destination));

        auto const distance =
            reinterpret_cast<std::intptr_t>(relay) - (reinterpret_cast<std::intptr_t>(read.mAddress) + 5);
        if (distance < std::numeric_limits<std::int32_t>::min()
            || distance > std::numeric_limits<std::int32_t>::max()) {
            VirtualFree(page, 0, MEM_RELEASE);

            sReads = {};
            return ll::makeStringError("Dropped item model relay is outside rel32 range");
        }

        read.mReplacement = {0xE8, 0, 0, 0, 0, 0x90, 0x90};

        auto const displacement = static_cast<std::int32_t>(distance);
        std::memcpy(read.mReplacement.data() + 1, &displacement, sizeof(displacement));
    }

    DWORD previous = 0;
    if (!VirtualProtect(page, kRelayPageSize, PAGE_EXECUTE_READ, &previous)) {
        VirtualFree(page, 0, MEM_RELEASE);

        sReads = {};
        return ll::makeStringError("Cannot protect dropped item model relays");
    }

    FlushInstructionCache(GetCurrentProcess(), page, kRelayPageSize);
    if (!writeReads(true)) {
        VirtualFree(page, 0, MEM_RELEASE);

        sReads = {};
        return ll::makeStringError("Cannot protect dropped item model read sites");
    }

    sRelayPage = page;

    sPatched = true;
    return {};
}

void restoreItemModelDroppedPatch() {
    if (!sPatched) return;
    auto const rendering = ItemModelDroppedContext::lockRendering();

    if (!writeReads(false)) return;
    VirtualFree(sRelayPage, 0, MEM_RELEASE);

    sRelayPage = nullptr;
    sReads     = {};
    sPatched   = false;
}

} // namespace companion
