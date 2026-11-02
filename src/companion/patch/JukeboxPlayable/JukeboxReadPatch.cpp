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

namespace {

enum class StackSource { FrameLocal, Rsi, Rdi };
enum class RecordQuery { MusicDisk, ComponentBased, Record };

struct JukeboxReadSpec {
    void*        mAddress;
    std::size_t  mSize;
    StackSource  mSource;
    std::int32_t mDisplacement;
    RecordQuery  mQuery;
    bool         mPreserveLevel = false;
};

struct JukeboxRead {
    unsigned char*                mAddress = nullptr;
    std::size_t                   mSize    = 0;
    std::array<unsigned char, 64> mOriginal{};
    std::array<unsigned char, 64> mReplacement{};
};

std::array<JukeboxRead, 11> sReads;
bool                        sPatched = false;

bool writeReads(bool install) {
    ll::thread::GlobalThreadPauser const paused;

    for (auto const& read : sReads) {
        auto const& expected = install ? read.mOriginal : read.mReplacement;
        if (std::memcmp(read.mAddress, expected.data(), read.mSize) != 0) {
            return false;
        }
    }

    std::array<DWORD, sReads.size()> protections{};

    std::size_t count = 0;
    for (; count < sReads.size(); ++count) {
        auto const& read = sReads[count];
        if (!VirtualProtect(read.mAddress, read.mSize, PAGE_EXECUTE_READWRITE, &protections[count])) {
            break;
        }
    }

    bool const ready = count == sReads.size();
    if (ready) {
        for (auto const& read : sReads) {
            auto const& bytes = install ? read.mReplacement : read.mOriginal;

            std::memcpy(read.mAddress, bytes.data(), read.mSize);
            FlushInstructionCache(GetCurrentProcess(), read.mAddress, read.mSize);
        }
    }

    while (count) {
        --count;

        DWORD ignored = 0;
        VirtualProtect(sReads[count].mAddress, sReads[count].mSize, protections[count], &ignored);
    }

    return ready;
}

} // namespace

ll::Expected<> applyJukeboxReadPatch() {
    if (sPatched) return {};
    using namespace ll::memory_literals;

    // Whole reads in client/BDS 26.51.1. Each receives its real native stack (including
    // the local copy in JukeboxBlock::use), retaining native insertion and eject.
    // Default Item getters are folded and must not be detoured globally.
    std::array const specs{
        JukeboxReadSpec{
                        "48 8B 08 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 01 48 8B 40 38 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 85 B0 00 00 00"_sig
                .resolve(),
                        25, StackSource::FrameLocal,
                        0xA8, RecordQuery::MusicDisk
        },
        JukeboxReadSpec{
                        "48 8B 08 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 01 48 8B 40 48 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 85 B0 00 00 00"_sig
                .resolve(),
                        25, StackSource::FrameLocal,
                        0xA8, RecordQuery::ComponentBased
        },
        JukeboxReadSpec{
                        "49 8B 04 24 48 8B 80 C0 00 00 00 48 8D 15 ?? ?? ?? ?? 4C 89 E1 FF 15 ?? ?? ?? ?? 49 89 C4 48 85 C0 0F 84 ?? ?? ?? ??"_sig
                .resolve(),
                        27, StackSource::FrameLocal,
                        0xA8, RecordQuery::Record
        },
        JukeboxReadSpec{
                        "48 8B 86 B8 02 00 00 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 08 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 01 48 8B 40 48 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 86 B8 02 00 00"_sig
                .resolve(),
                        41, StackSource::Rsi,
                        0x2B0, RecordQuery::ComponentBased
        },
        JukeboxReadSpec{
                        "48 8B 03 48 8B 80 C0 00 00 00 48 8D 15 ?? ?? ?? ?? 48 89 D9 FF 15 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 48 89 F1"_sig
                .resolve(),
                        26, StackSource::Rsi,
                        0x2B0, RecordQuery::Record
        },
        JukeboxReadSpec{
                        "48 8B 8E 78 02 00 00 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 09 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 11 48 8B 52 48 49 89 C6 48 89 D0 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 86 78 02 00 00"_sig
                .resolve(),
                        47, StackSource::Rsi,
                        0x270, RecordQuery::ComponentBased,
                        true
        },
        JukeboxReadSpec{
                        "48 8B 03 48 8B 80 C0 00 00 00 48 8D 15 ?? ?? ?? ?? 48 89 D9 FF 15 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? F3 0F 10 40 38"_sig
                .resolve(),
                        26, StackSource::Rsi,
                        0x270, RecordQuery::Record
        },
#ifdef LL_PLAT_C
        JukeboxReadSpec{
                        "48 8B 87 B8 02 00 00 48 85 C0 74 57 48 8B 08 48 85 C9 74 4F 48 8B 01 48 8B 40 48 FF 15 ?? ?? ?? ?? 84 C0 74 3E 48 8B 87 B8 02 00 00"_sig
                .resolve(),
                        33, StackSource::Rdi,
                        0x2B0, RecordQuery::ComponentBased
        },
        JukeboxReadSpec{
                        "48 8B 87 B8 02 00 00 48 85 C0 74 32 48 8B 38 48 85 FF 74 2A E8 ?? ?? ?? ?? 48 8B 0F 4C 8B 81 C0 00 00 00 48 89 F9 48 89 C2 4C 89 C0 FF 15 ?? ?? ?? ?? 48 85 C0 74 07 8B 70 3C EB 02"_sig
                .resolve(),
                        50, StackSource::Rdi,
                        0x2B0, RecordQuery::Record
        },
#else
        // BDS getComparatorSignal: the actor remains in RSI through both reads.
        JukeboxReadSpec{
            "48 8B 8E B8 02 00 00 48 85 C9 74 DE 48 8B 09 48 85 C9 74 D6 48 8B 01 48 8B 40 48 FF 15 ?? ?? ?? ?? 84 C0 74 C3 48 8B 8E B8 02 00 00"_sig
                .resolve(),
            33,
            StackSource::Rsi,
            0x2B0,
            RecordQuery::ComponentBased
        },
        JukeboxReadSpec{
            "48 8B 8E B8 02 00 00 48 85 C9 B8 00 00 00 00 74 B4 48 8B 31 48 85 F6 74 AC E8 ?? ?? ?? ?? 48 8B 0E 4C 8B 81 C0 00 00 00 48 89 F1 48 89 C2 4C 89 C0 FF 15 ?? ?? ?? ?? 48 89 C1 31 C0 48 85 C9 74 84 8B 41 3C"_sig
                .resolve(),
            55,
            StackSource::Rsi,
            0x2B0,
            RecordQuery::Record
        },
#endif
        // onChanged starts sound after insertion by a hopper or a container change.
        JukeboxReadSpec{
                        "48 8B 86 88 02 00 00 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 08 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 01 48 8B 40 48 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 86 88 02 00 00"_sig
                .resolve(),
                        41, StackSource::Rsi,
                        0x280, RecordQuery::ComponentBased
        },
        JukeboxReadSpec{
                        "49 8B 06 48 8B 80 C0 00 00 00 48 8D 15 ?? ?? ?? ?? 4C 89 F1 FF 15 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 80 BE 1C 03 00 00 00"_sig
                .resolve(),
                        26, StackSource::Rsi,
                        0x280, RecordQuery::Record
        },
    };

    for (std::size_t i = 0; i < specs.size(); ++i) {
        auto const& spec = specs[i];
        if (!spec.mAddress) {
            return ll::makeStringError("Jukebox read signature not found");
        }

        if (spec.mSize > sReads[i].mOriginal.size() || spec.mSize < (spec.mPreserveLevel ? 22u : 19u)) {
            return ll::makeStringError("Invalid jukebox read size");
        }

        for (std::size_t j = 0; j < i; ++j) {
            auto const a = reinterpret_cast<std::uintptr_t>(spec.mAddress);
            auto const b = reinterpret_cast<std::uintptr_t>(specs[j].mAddress);

            if (a < b + specs[j].mSize && b < a + spec.mSize) {
                return ll::makeStringError("Overlapping jukebox reads");
            }
        }
    }

    for (std::size_t i = 0; i < specs.size(); ++i) {
        auto const& spec = specs[i];

        auto& read    = sReads[i];
        read.mAddress = static_cast<unsigned char*>(spec.mAddress);
        read.mSize    = spec.mSize;

        std::memcpy(read.mOriginal.data(), read.mAddress, read.mSize);
        read.mReplacement.fill(0x90);

        std::size_t cursor = 0;
        if (spec.mPreserveLevel) {
            // tick keeps the ILevel* returned in RAX in nonvolatile R14.
            read.mReplacement[cursor++] = 0x49;
            read.mReplacement[cursor++] = 0x89;
            read.mReplacement[cursor++] = 0xC6;
        }

        read.mReplacement[cursor++] = 0x48;
        read.mReplacement[cursor++] = 0x8D; // lea rcx,[native stack source + disp32]
        read.mReplacement[cursor++] = spec.mSource == StackSource::FrameLocal ? 0x8D
                                    : spec.mSource == StackSource::Rsi        ? 0x8E
                                                                              : 0x8F;

        std::memcpy(read.mReplacement.data() + cursor, &spec.mDisplacement, sizeof(spec.mDisplacement));
        cursor += sizeof(spec.mDisplacement);

        read.mReplacement[cursor++] = 0x48;
        read.mReplacement[cursor++] = 0xB8; // mov rax,imm64

        auto const destination =
            spec.mQuery == RecordQuery::MusicDisk        ? reinterpret_cast<std::uintptr_t>(&readJukeboxMusicDisk)
            : spec.mQuery == RecordQuery::ComponentBased ? reinterpret_cast<std::uintptr_t>(&readJukeboxComponentBased)
                                                         : reinterpret_cast<std::uintptr_t>(&readJukeboxRecord);

        std::memcpy(read.mReplacement.data() + cursor, &destination, sizeof(destination));
        cursor += sizeof(destination);

        read.mReplacement[cursor++] = 0xFF;
        read.mReplacement[cursor]   = 0xD0; // call rax, using the native shadow space and alignment
    }

    if (!writeReads(true)) {
        sReads = {};
        return ll::makeStringError("Cannot install jukebox reads");
    }

    sPatched = true;
    return {};
}

void restoreJukeboxReadPatch() {
    if (!sPatched || !writeReads(false)) return;

    sPatched = false;
    sReads   = {};
}

} // namespace companion
