#include "companion/patch/JukeboxPlayable/JukeboxReadPatch.h"

#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableBehavior.h"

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

// The predicate window ends before the native test of AL on both builds.
static constexpr std::size_t JukeboxReadSize = 34;
using JukeboxReadBytes                       = std::array<unsigned char, JukeboxReadSize>;

static unsigned char*   sAddress = nullptr;
static JukeboxReadBytes sOriginal{};
static JukeboxReadBytes sReplacement{};

static bool writeRead(unsigned char* address, JukeboxReadBytes const& expected, JukeboxReadBytes const& replacement) {
    ll::thread::GlobalThreadPauser const paused;
    if (std::memcmp(address, expected.data(), expected.size()) != 0) return false;

    DWORD protection = 0;
    if (!VirtualProtect(address, replacement.size(), PAGE_EXECUTE_READWRITE, &protection)) return false;

    std::memcpy(address, replacement.data(), replacement.size());
    FlushInstructionCache(GetCurrentProcess(), address, replacement.size());

    DWORD ignored = 0;
    VirtualProtect(address, replacement.size(), protection, &ignored);
    return true;
}

ll::Expected<> applyJukeboxReadPatch() {
    if (sAddress) return {};
    using namespace ll::memory_literals;

    // JukeboxBlock::use inlines isMusicDisk before calling the playback resolver.
    auto* const address = static_cast<unsigned char*>(
        "48 8B 85 10 01 00 00 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 40 38 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 45 84 ED 0F 84 ?? ?? ?? ??"_sig
            .resolve()
    );
    if (!address) return ll::makeStringError("Jukebox interaction predicate signature not found");

    std::memcpy(sOriginal.data(), address, sOriginal.size());
    sReplacement.fill(0x90);

    // lea rcx,[rbp+108h]; mov rax,imm64; call rax. The original stack is retained for insertion.
    constexpr std::array<unsigned char, 9> LoadStack{0x48, 0x8D, 0x8D, 0x08, 0x01, 0, 0, 0x48, 0xB8};
    std::memcpy(sReplacement.data(), LoadStack.data(), LoadStack.size());

    auto const predicate = reinterpret_cast<std::uintptr_t>(&readJukeboxMusicDisk);
    std::memcpy(sReplacement.data() + LoadStack.size(), &predicate, sizeof(predicate));

    sReplacement[LoadStack.size() + sizeof(predicate)]     = 0xFF;
    sReplacement[LoadStack.size() + sizeof(predicate) + 1] = 0xD0;

    if (!writeRead(address, sOriginal, sReplacement)) {
        return ll::makeStringError("Cannot patch jukebox predicate");
    }

    sAddress = address;
    return {};
}

void restoreJukeboxReadPatch() {
    if (sAddress && writeRead(sAddress, sReplacement, sOriginal)) sAddress = nullptr;
}

} // namespace companion
