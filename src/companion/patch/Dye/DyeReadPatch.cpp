#include "companion/patch/Dye/DyeReadPatch.h"

#include "companion/component/behavior/Dye/DyeBehavior.h"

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

namespace companion {

namespace {

enum class StackSource { FramePointer, FrameLocal, R12, R14, R15 };
enum class DyeQuery { Predicate, Color };

struct DyeReadSpec {
    void*         mAddress;
    std::size_t   mSize;
    StackSource   mSource;
    std::uint32_t mDisplacement;
    DyeQuery      mQuery;
};

struct DyeRead {
    unsigned char*                mAddress = nullptr;
    std::size_t                   mSize    = 0;
    std::array<unsigned char, 40> mOriginal{};
    std::array<unsigned char, 40> mReplacement{};
};

#ifdef LL_PLAT_C
std::array<DyeRead, 18> sReads;
#else
std::array<DyeRead, 15> sReads;
#endif

bool sPatched = false;

bool writeReads(bool install) {
    ll::thread::GlobalThreadPauser const paused;
    std::array<DWORD, sReads.size()>     protection{};

    std::size_t count = 0;
    for (; count < sReads.size(); ++count) {
        if (!VirtualProtect(sReads[count].mAddress, sReads[count].mSize, PAGE_EXECUTE_READWRITE, &protection[count])) {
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
        VirtualProtect(sReads[count].mAddress, sReads[count].mSize, protection[count], &ignored);
    }

    return ready;
}

} // namespace

ll::Expected<> applyDyeReadPatch() {
    if (sPatched) return {};
    using namespace ll::memory_literals;

    // Whole query sequences, client/BDS 26.51.1. Each source is the original stack
    // or its native NBT-preserving copy. Native item identity, recipe results,
    // restrictions, weighted mixing and inventory actions remain unchanged.
    std::array const specs{
        DyeReadSpec{
                    "48 8B 85 A8 01 00 00 48 8B 40 08 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0"_sig
                .resolve(),
                    40, StackSource::FramePointer,
                    0x1A8,       DyeQuery::Predicate // Server loom input.
        },
        DyeReadSpec{
                    "48 8B 85 A8 01 00 00 48 8B 40 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 88 85 D7 01 00 00"_sig
                .resolve(),
                    30, StackSource::FramePointer,
                    0x1A8,       DyeQuery::Color // Server loom result.
        },
        DyeReadSpec{
                    "48 8B 85 90 00 00 00 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0"_sig.resolve(),
                    26, StackSource::FrameLocal,
                    0x88,        DyeQuery::Predicate // CauldronBlock::use.
        },
        DyeReadSpec{
                    "49 8B 47 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0"_sig.resolve(),
                    23, StackSource::R15,
                    0,           DyeQuery::Predicate // Cauldron mix input.
        },
        DyeReadSpec{
                    "49 8B 47 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 31 C9 3C 0F"_sig.resolve(),
                    23, StackSource::R15,
                    0,           DyeQuery::Color // Cauldron mix palette index.
        },
        DyeReadSpec{
                    "48 8B 0E 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 4C 8D AD B8 00 00 00"_sig.resolve(),
                    19, StackSource::FrameLocal,
                    0x38,        DyeQuery::Predicate // Banner shaped pattern.
        },
        DyeReadSpec{
                    "48 8B 0F 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 4C 8D AD B8 00 00 00"_sig.resolve(),
                    19, StackSource::FrameLocal,
                    0x38,        DyeQuery::Predicate // Banner special pattern.
        },
#ifdef LL_PLAT_C
        DyeReadSpec{
                    "48 8B 85 80 01 00 00 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0"_sig
                .resolve(),
                    36, StackSource::FrameLocal,
                    0x178,       DyeQuery::Predicate // Banner assembly input.
        },
        DyeReadSpec{
                    "48 8B 85 80 01 00 00 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 0F B6 C0"_sig.resolve(),
                    26, StackSource::FrameLocal,
                    0x178,       DyeQuery::Color // Banner assembly color.
        },
#else
        DyeReadSpec{
            "48 8B 85 88 01 00 00 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0"_sig
                .resolve(),
            36,
            StackSource::FrameLocal,
            0x180,
            DyeQuery::Predicate // BDS banner assembly, 0x2C6AE89.
        },
        DyeReadSpec{
            "48 8B 85 88 01 00 00 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 0F B6 C0"_sig.resolve(),
            26,
            StackSource::FrameLocal,
            0x180,
            DyeQuery::Color // BDS banner assembly, 0x2C6AEB1.
        },
#endif
        DyeReadSpec{
                    "48 8B 0B 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 48 8D 1D"_sig.resolve(),
                    24, StackSource::FrameLocal,
                    0xC8,        DyeQuery::Predicate // Firework crafting input.
        },
        DyeReadSpec{
                    "49 8B 09 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 88 45 40"_sig.resolve(),
                    19, StackSource::FrameLocal,
                    0xC8,        DyeQuery::Color // Firework crafting color.
        },
#ifdef LL_PLAT_C
        DyeReadSpec{
                    "48 8B 45 D8 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 3C 0F"_sig.resolve(),
                    23, StackSource::FrameLocal,
                    0xFFFFFFD0u, DyeQuery::Color // Sign text, local [RBP-30h].
        },
#else
        DyeReadSpec{
            "48 8B 45 C8 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 3C 0F"_sig.resolve(),
            23,
            StackSource::FrameLocal,
            0xFFFFFFC0u,
            DyeQuery::Color // BDS sign text, [RBP-40h], 0x8B56403.
        },
#endif
        DyeReadSpec{
                    "48 8B 41 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 8B 8F D8 01 00 00"_sig
                .resolve(),
                    23, StackSource::R15,
                    0,           DyeQuery::Predicate // Actor dye interaction input.
        },
        DyeReadSpec{
                    "48 8B 41 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 41 B3 0F 41 28 C3"_sig.resolve(),
                    23, StackSource::R15,
                    0,           DyeQuery::Color // Actor dye interaction color.
        },
#ifdef LL_PLAT_C
        DyeReadSpec{
                    "49 8B 45 00 48 8B 80 80 00 00 00 4C 89 E9 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 48 63 83 E0 00 00 00"_sig
                .resolve(),
                    20, StackSource::R12,
                    0,           DyeQuery::Predicate // Loom preview input.
        },
        DyeReadSpec{
                    "49 8B 44 24 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 88 85 1F 02 00 00"_sig.resolve(),
                    24, StackSource::R12,
                    0,           DyeQuery::Color // Loom preview color.
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0"_sig.resolve(),
                    23, StackSource::R14,
                    0,           DyeQuery::Predicate // Sign interaction input.
        },
#endif
    };

    // A second cauldron path enters the original virtual call ten bytes into
    // the query. Redirect that conditional edge to the complete replacement.
    auto* const entry =
        static_cast<unsigned char*>("0F 84 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 8D 8D 88 00 00 00"_sig.resolve());
    if (!entry) {
        return ll::makeStringError("Cauldron dye entry signature not found");
    }

    for (std::size_t i = 0; i < specs.size(); ++i) {
        if (!specs[i].mAddress) return ll::makeStringError("Dye read signature not found");

        auto const address  = reinterpret_cast<std::uintptr_t>(specs[i].mAddress);
        auto const redirect = reinterpret_cast<std::uintptr_t>(entry);

        if (address < redirect + 6 && redirect < address + specs[i].mSize) {
            return ll::makeStringError("Overlapping cauldron dye entry");
        }

        for (std::size_t j = 0; j < i; ++j) {
            auto const a = reinterpret_cast<std::uintptr_t>(specs[i].mAddress);
            auto const b = reinterpret_cast<std::uintptr_t>(specs[j].mAddress);

            if (a < b + specs[j].mSize && b < a + specs[i].mSize) {
                return ll::makeStringError("Overlapping dye reads");
            }
        }
    }

    for (std::size_t i = 0; i < specs.size(); ++i) {
        auto&       read = sReads[i];
        auto const& spec = specs[i];

        read.mAddress = static_cast<unsigned char*>(spec.mAddress);
        read.mSize    = spec.mSize;

        std::memcpy(read.mOriginal.data(), read.mAddress, read.mSize);
        read.mReplacement.fill(0x90);

        std::size_t cursor = 0;
        if (spec.mSource == StackSource::FramePointer || spec.mSource == StackSource::FrameLocal) {
            // MOV loads a stack pointer; LEA addresses a native local stack copy.
            read.mReplacement[cursor++] = 0x48;
            read.mReplacement[cursor++] = spec.mSource == StackSource::FramePointer ? 0x8B : 0x8D;
            read.mReplacement[cursor++] = 0x8D;

            std::memcpy(read.mReplacement.data() + cursor, &spec.mDisplacement, sizeof(spec.mDisplacement));
            cursor += sizeof(spec.mDisplacement);
        } else {
            read.mReplacement[cursor++] = 0x4C;
            read.mReplacement[cursor++] = 0x89;
            read.mReplacement[cursor++] = spec.mSource == StackSource::R12 ? 0xE1
                                        : spec.mSource == StackSource::R14 ? 0xF1
                                                                           : 0xF9;
        }

        read.mReplacement[cursor++] = 0x48;
        read.mReplacement[cursor++] = 0xB8; // mov rax,imm64

        auto const destination = spec.mQuery == DyeQuery::Predicate
                                   ? reinterpret_cast<std::uintptr_t>(&isStackDye)
                                   : reinterpret_cast<std::uintptr_t>(&readStackDyeColor);

        std::memcpy(read.mReplacement.data() + cursor, &destination, sizeof(destination));
        cursor += sizeof(destination);

        read.mReplacement[cursor++] = 0xFF;
        read.mReplacement[cursor]   = 0xD0; // call rax
    }

    auto& redirect    = sReads.back();
    redirect.mAddress = entry;
    redirect.mSize    = 6;

    std::memcpy(redirect.mOriginal.data(), entry, redirect.mSize);

    std::int32_t oldDelta = 0;
    std::memcpy(&oldDelta, entry + 2, sizeof(oldDelta));

    auto const end    = reinterpret_cast<std::intptr_t>(entry) + 6;
    auto const target = reinterpret_cast<std::intptr_t>(specs[2].mAddress);
    auto const delta  = target - end;

    if (entry[0] != 0x0F || entry[1] != 0x84 || end + oldDelta != target + 10
        || delta < std::numeric_limits<std::int32_t>::min() || delta > std::numeric_limits<std::int32_t>::max()) {
        return ll::makeStringError("Unexpected cauldron dye entry target");
    }

    redirect.mReplacement = redirect.mOriginal;

    auto const newDelta = static_cast<std::int32_t>(delta);
    std::memcpy(redirect.mReplacement.data() + 2, &newDelta, sizeof(newDelta));

    if (!writeReads(true)) {
        sReads = {};
        return ll::makeStringError("Cannot protect dye read sites");
    }

    sPatched = true;
    return {};
}

void restoreDyeReadPatch() {
    if (!sPatched || !writeReads(false)) return;

    sPatched = false;
    sReads   = {};
}

} // namespace companion
