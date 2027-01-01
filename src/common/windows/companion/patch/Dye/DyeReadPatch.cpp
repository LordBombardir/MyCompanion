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

enum class DyeStackSource { FramePointer, FrameLocal, R14, R15 };
enum class DyeQuery { Predicate, Color };

struct DyeReadSpec {
    void*          mAddress;
    std::size_t    mSize;
    DyeStackSource mSource;
    std::uint32_t  mDisplacement;
    DyeQuery       mQuery;
};

struct DyeRead {
    unsigned char*                mAddress = nullptr;
    std::size_t                   mSize    = 0;
    std::array<unsigned char, 44> mOriginal{};
    std::array<unsigned char, 44> mReplacement{};
};

#ifdef LL_PLAT_C
static std::array<DyeRead, 18> sReads;
#else
static std::array<DyeRead, 16> sReads;
#endif

static bool sPatched = false;

static bool writeReads(bool install) {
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

ll::Expected<> applyDyeReadPatch() {
    if (sPatched) return {};
    using namespace ll::memory_literals;

    // Whole query sequences. Each source is the original stack or its native NBT-preserving copy.
#ifdef LL_PLAT_S
    std::array const specs{
        // Loom input and result use the ItemStack pointer stored in the crafting frame.
        DyeReadSpec{
                    "48 8B 85 B8 01 00 00 48 8B 40 08 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 41 0F B6 46 10"_sig
                .resolve(),
                    44, DyeStackSource::FramePointer,
                    0x1B8,       DyeQuery::Predicate
        },
        DyeReadSpec{
                    "48 8B 85 B8 01 00 00 48 8B 40 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 88 85 E7 01 00 00 48 8B BD B8 00 00 00"_sig
                .resolve(),
                    30, DyeStackSource::FramePointer,
                    0x1B8,       DyeQuery::Color
        },
        // Cauldron use and mix.
        DyeReadSpec{
                    "48 8B 85 90 00 00 00 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 0F 84 ?? ?? ?? ??"_sig
                .resolve(),
                    26, DyeStackSource::FrameLocal,
                    0x88,        DyeQuery::Predicate
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 74 ?? 49 8B 46 08"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Predicate
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 31 C9 3C 0F 0F 87 ?? ?? ?? ??"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Color
        },
        // Shaped/special banner patterns and palette selection during assembly.
        DyeReadSpec{
                    "49 8B 0F 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 89 F2"_sig.resolve(),
                    19, DyeStackSource::FrameLocal,
                    0x40,        DyeQuery::Predicate
        },
        DyeReadSpec{
                    "48 8B 0E 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 48 8D 1D ?? ?? ?? ??"_sig.resolve(),
                    19, DyeStackSource::FrameLocal,
                    0x40,        DyeQuery::Predicate
        },
        DyeReadSpec{
                    "48 8B 85 70 01 00 00 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 48 8B 85 70 01 00 00"_sig
                .resolve(),
                    36, DyeStackSource::FrameLocal,
                    0x168,       DyeQuery::Predicate
        },
        DyeReadSpec{
                    "48 8B 85 70 01 00 00 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 90 0F B6 C0 89 85 B4 02 00 00"_sig
                .resolve(),
                    26, DyeStackSource::FrameLocal,
                    0x168,       DyeQuery::Color
        },
        // Firework crafting.
        DyeReadSpec{
                    "48 8B 0B 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 48 8D 1D ?? ?? ?? ??"_sig
                .resolve(),
                    24, DyeStackSource::FrameLocal,
                    0xC8,        DyeQuery::Predicate
        },
        DyeReadSpec{
                    "49 8B 09 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 90 88 45 40 48 8B 95 B8 01 00 00"_sig.resolve(),
                    19, DyeStackSource::FrameLocal,
                    0xC8,        DyeQuery::Color
        },
        // Sign interaction checks the same local copy for both queries.
        DyeReadSpec{
                    "48 8B 45 C8 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 4C 8B 85 38 01 00 00"_sig
                .resolve(),
                    23, DyeStackSource::FrameLocal,
                    0xFFFFFFC0u, DyeQuery::Predicate
        },
        DyeReadSpec{
                    "48 8B 45 C8 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 0F 84 ?? ?? ?? ??"_sig
                .resolve(),
                    23, DyeStackSource::FrameLocal,
                    0xFFFFFFC0u, DyeQuery::Color
        },
        // Actor interaction reads the selected hand stack from R14.
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ??"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Predicate
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 41 B7 0F 41 28 C7 48 8B 4B 10"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Color
        },
    };
#else
    std::array const specs{
        DyeReadSpec{
                    "48 8B 85 B8 01 00 00 48 8B 40 08 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 41 0F B6 46 10"_sig
                .resolve(),
                    44, DyeStackSource::FramePointer,
                    0x1B8,       DyeQuery::Predicate // Loom crafting input.
        },
        DyeReadSpec{
                    "48 8B 85 B8 01 00 00 48 8B 40 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 88 85 E7 01 00 00 48 8B BD B8 00 00 00"_sig
                .resolve(),
                    30, DyeStackSource::FramePointer,
                    0x1B8,       DyeQuery::Color // Loom crafting result.
        },
        DyeReadSpec{
                    "48 8B 85 90 00 00 00 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 0F 84 ?? ?? ?? ??"_sig
                .resolve(),
                    26, DyeStackSource::FrameLocal,
                    0x88,        DyeQuery::Predicate // CauldronBlock::use.
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 74 ?? 49 8B 46 08"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Predicate // Cauldron mix input.
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 31 C9 3C 0F 0F 87 ?? ?? ?? ??"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Color // Cauldron mix palette index.
        },
        DyeReadSpec{
                    "49 8B 4D 00 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ??"_sig.resolve(),
                    20, DyeStackSource::FrameLocal,
                    0x40,        DyeQuery::Predicate // Banner shaped pattern.
        },
        DyeReadSpec{
                    "48 8B 0F 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 4C 8D B5 C0 00 00 00"_sig.resolve(),
                    19, DyeStackSource::FrameLocal,
                    0x40,        DyeQuery::Predicate // Banner special pattern.
        },
        DyeReadSpec{
                    "48 8B 85 78 01 00 00 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 48 8B 85 78 01 00 00"_sig
                .resolve(),
                    36, DyeStackSource::FrameLocal,
                    0x170,       DyeQuery::Predicate // Banner assembly input.
        },
        DyeReadSpec{
                    "48 8B 85 78 01 00 00 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 90 0F B6 C0 89 85 A4 02 00 00"_sig
                .resolve(),
                    26, DyeStackSource::FrameLocal,
                    0x170,       DyeQuery::Color // Banner assembly color.
        },
        DyeReadSpec{
                    "48 8B 0B 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 90 48 8D 1D ?? ?? ?? ??"_sig
                .resolve(),
                    24, DyeStackSource::FrameLocal,
                    0xC8,        DyeQuery::Predicate // Firework crafting input.
        },
        DyeReadSpec{
                    "49 8B 09 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 90 88 45 40 48 8B 95 B8 01 00 00"_sig.resolve(),
                    19, DyeStackSource::FrameLocal,
                    0xC8,        DyeQuery::Color // Firework crafting color.
        },
        DyeReadSpec{
                    "48 8B 45 D8 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 31 C9"_sig.resolve(),
                    23, DyeStackSource::FrameLocal,
                    0xFFFFFFD0u, DyeQuery::Color // Sign text, local [RBP-30h].
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ??"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Predicate // Actor dye interaction input.
        },
        DyeReadSpec{
                    "49 8B 46 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 41 B7 0F 41 28 C7 48 8B 4B 10"_sig
                .resolve(),
                    23, DyeStackSource::R14,
                    0,           DyeQuery::Color // Actor dye interaction color.
        },
        DyeReadSpec{
                    "49 8B 04 24 48 8B 80 80 00 00 00 4C 89 E1 FF 15 ?? ?? ?? ?? 90 84 C0 74 ?? 48 63 87 E0 00 00 00"_sig
                .resolve(),
                    20, DyeStackSource::R15,
                    0,           DyeQuery::Predicate // Loom preview input.
        },
        DyeReadSpec{
                    "49 8B 47 08 48 8B 08 48 8B 01 48 8B 80 88 00 00 00 FF 15 ?? ?? ?? ?? 88 85 F8 01 00 00 48 8B 9D B8 00 00 00"_sig
                .resolve(),
                    23, DyeStackSource::R15,
                    0,           DyeQuery::Color // Loom preview color.
        },
        DyeReadSpec{
                    "49 8B 47 08 48 8B 08 48 8B 01 48 8B 80 80 00 00 00 FF 15 ?? ?? ?? ?? 84 C0 48 8B BC 24 60 01 00 00"_sig
                .resolve(),
                    23, DyeStackSource::R15,
                    0,           DyeQuery::Predicate // Sign interaction input.
        },
    };
#endif

    static_assert(specs.size() + 1 == sReads.size());

    // A second cauldron path enters the original virtual call ten bytes into
    // the query. Redirect that conditional edge to the complete replacement.
    auto* const entry = static_cast<unsigned char*>(
#ifdef LL_PLAT_C
        "0F 84 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 8D 8D 88 00 00 00 E8 ?? ?? ?? ?? 90 84 85 78 02 00 00"_sig
#else
        "0F 84 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 8D 8D 88 00 00 00 E8 ?? ?? ?? ?? 90 84 85 7C 02 00 00"_sig
#endif
            .resolve()
    );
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
        if (spec.mSource == DyeStackSource::FramePointer || spec.mSource == DyeStackSource::FrameLocal) {
            // MOV loads a stack pointer; LEA addresses a native local stack copy.
            read.mReplacement[cursor++] = 0x48;
            read.mReplacement[cursor++] = spec.mSource == DyeStackSource::FramePointer ? 0x8B : 0x8D;
            read.mReplacement[cursor++] = 0x8D;

            std::memcpy(read.mReplacement.data() + cursor, &spec.mDisplacement, sizeof(spec.mDisplacement));
            cursor += sizeof(spec.mDisplacement);
        } else {
            read.mReplacement[cursor++] = 0x4C;
            read.mReplacement[cursor++] = 0x89;
            read.mReplacement[cursor++] = spec.mSource == DyeStackSource::R14 ? 0xF1 : 0xF9;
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
