#include "companion/patch/CookingFuel/FurnaceBurnDurationPatch.h"

#include "companion/component/behavior/CookingFuel/FurnaceCookingContext.h"

#include <ll/api/memory/Signature.h>
#include <ll/api/thread/GlobalThreadPauser.h>
#include <mc/world/level/block/actor/FurnaceBlockActor.h>
#include <mc/world/level/block/actor/component/IVanillaTickBlockActorComponent.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <xmmintrin.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace companion {

static constexpr std::size_t FurnaceBurnDurationPatchSize = 23;
using FurnaceBurnDurationPatchBytes                       = std::array<unsigned char, FurnaceBurnDurationPatchSize>;

static unsigned char*                sAddress = nullptr;
static FurnaceBurnDurationPatchBytes sOriginal{};
static FurnaceBurnDurationPatchBytes sReplacement{};
static std::atomic_bool              sEnabled{false};

static void storeBurnDuration(float duration, IVanillaTickBlockActorComponent& component) {
    auto& furnace = static_cast<FurnaceBlockActor&>(component.getBlockActor());
    if (sEnabled) {
        auto const& fuel     = furnace.getItem(FurnaceBlockActor::SlotFuel);
        float const interval = static_cast<float>(furnace.mBurnInterval);

        duration = FurnaceCookingContext::burnDuration(fuel, interval).value_or(duration);
        FurnaceCookingContext::onFuelConsumed(fuel, interval, duration);
    }

    // Match the original cvttss2si, including its result for out-of-range floats.
    int const ticks      = _mm_cvttss_si32(_mm_set_ss(duration));
    furnace.mLitTime     = ticks;
    furnace.mLitDuration = ticks;
}

static bool writePatch(
    unsigned char*                       address,
    FurnaceBurnDurationPatchBytes const& expected,
    FurnaceBurnDurationPatchBytes const& replacement
) {
    ll::thread::GlobalThreadPauser const paused;
    if (std::memcmp(address, expected.data(), expected.size()) != 0) return false;

    DWORD protection = 0;
    if (!VirtualProtect(address, replacement.size(), PAGE_EXECUTE_READWRITE, &protection)) return false;

    std::memcpy(address, replacement.data(), replacement.size());
    FlushInstructionCache(GetCurrentProcess(), address, replacement.size());
    VirtualProtect(address, replacement.size(), protection, &protection);
    return true;
}

ll::Expected<> applyFurnaceBurnDurationPatch() {
    if (sEnabled) return {};
    if (sAddress) {
        restoreFurnaceBurnDurationPatch();
        if (sAddress) return ll::makeStringError("Could not remove previous furnace burn duration patch");
    }

    using namespace ll::memory_literals;
    // TODO: Request a stack-aware burn duration API. BDS inlines getBurnDuration in tick.
    // Both native duration paths reach these stores; RSI is the tick interface, XMM0 is the duration.
    auto* const address = static_cast<unsigned char*>(
        "F3 0F 2C C0 89 86 48 02 00 00 89 86 4C 02 00 00 48 8D 8D 80 01 00 00 E8 ?? ?? ?? ?? 83 BE 48 02 00 00 00"_sig
            .resolve()
    );
    if (!address) return ll::makeStringError("Furnace burn duration stores not found");

    std::memcpy(sOriginal.data(), address, sOriginal.size());
    sReplacement = {
        0x48, 0x89, 0xF2,                                  // mov rdx,rsi (second argument)
        0x48, 0xB8, 0,    0,    0,    0,    0,    0, 0, 0, // mov rax,adapter
        0xFF, 0xD0,                                        // call rax
        0x48, 0x8D, 0x8D, 0x80, 0x01, 0x00, 0x00,          // lea rcx,[rbp+180h]
        0x90,
    };
    auto const adapter = reinterpret_cast<std::uintptr_t>(&storeBurnDuration);
    std::memcpy(sReplacement.data() + 5, &adapter, sizeof(adapter));

    if (!writePatch(address, sOriginal, sReplacement))
        return ll::makeStringError("Could not patch furnace burn duration");
    sAddress = address;
    sEnabled = true;
    return {};
}

void restoreFurnaceBurnDurationPatch() {
    sEnabled = false;
    if (sAddress && writePatch(sAddress, sReplacement, sOriginal)) sAddress = nullptr;
}

} // namespace companion
