#include "companion/component/behavior/MaxStackSize/NetworkStackCountHook.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/interop/cereal/NetworkStackSerializedData.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#include <entt/meta/meta.hpp>

#include <mc/deps/core/utility/ReadOnlyBinaryStream.h>
#include <mc/deps/nbt/NbtIo.h>
#include <mc/util/StringByteInput.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/NetworkItemStackDescriptor.h>

#include <algorithm>
#include <cstdint>
#include <optional>

namespace companion {

static void* sDescriptorReadTarget   = nullptr;
static bool  sDescriptorReadHooked   = false;
static void* sCerealDescriptorTarget = nullptr;
static bool  sCerealDescriptorHooked = false;

// Destination type identity observed in the client 26.51.1 converter.
static_assert(entt::type_hash<NetworkItemStackDescriptor>::value() == 0x76797C3B);

static std::optional<int> peekStackCount(ReadOnlyBinaryStream const& stream) {
    if (stream.mHasOverflowed || stream.mReadPointer > stream.mView.size()) {
        return std::nullopt;
    }

    // The native reader consumes a signed varint item ID and an unsigned LE short
    // count. Use a separate view so errors and cursor changes stay with origin().
    ReadOnlyBinaryStream preview(stream.mView.substr(static_cast<size_t>(stream.mReadPointer)), false);

    auto const id = preview.getVarInt();
    if (!id || *id == 0 || *id == -1) {
        return std::nullopt;
    }

    auto const count = preview.getUnsignedShort();
    if (!count) {
        return std::nullopt;
    }

    return static_cast<int>(*count);
}

static std::optional<int> getDescriptorStackLimit(NetworkItemStackDescriptor const& descriptor) {
    std::string_view data = descriptor.mUserDataBuffer.get();
    if (data.size() < 2) {
        return std::nullopt;
    }

    auto const header =
        static_cast<unsigned char>(data[0]) | (static_cast<unsigned int>(static_cast<unsigned char>(data[1])) << 8);
    if (header == 0xffff) {
        // Item::writeUserData writes short(-1), byte(1), then ordinary LE NBT.
        if (data.size() < 3 || data[2] != 1) {
            return std::nullopt;
        }
        data.remove_prefix(3);
    } else if (header > 0 && header <= 0x7fff && header <= data.size() - 2) {
        // Older length-prefixed NBT representation accepted by Item::readUserData.
        data = data.substr(2, header);
    } else {
        return std::nullopt;
    }

    StringByteInput input(data);

    auto tag = NbtIo::read(input);
    if (!tag || !*tag) {
        return std::nullopt;
    }

    ItemStack stack;

    stack.mUserData = std::move(*tag);
    return MaxStackSizeComponent::get(stack);
}

static void restoreStackCount(NetworkItemStackDescriptor& descriptor, int count) {
    if (count <= 64 || count > 99 || descriptor.mStackSize != 64) {
        return;
    }

    auto const size = getDescriptorStackLimit(descriptor);
    if (size && *size > 64 && *size <= 99) {
        descriptor.mStackSize = static_cast<ushort>(std::min(count, *size));
    }
}

// The binary reader clamps the unsigned-short count to [1,64].
// Wait for successful native decoding and actual component NBT before restoring
// the count. Vanilla items, malformed packets, net IDs and stream state stay native.
LL_STATIC_HOOK(
    NetworkStackCountReadHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDescriptorReadTarget),
    Bedrock::Result<NetworkItemStackDescriptor>,
    ReadOnlyBinaryStream& stream
) {
    auto const count = peekStackCount(stream);

    auto result = origin(stream);
    if (result && count) {
        restoreStackCount(*result, *count);
    }

    return result;
}

// Cereal inlines its own [1,64] clamp without calling the binary reader above.
// Keep return storage explicit: RCX = output, RDX = destination, R8 = source.
// Borrow the game's wrappers without copying or owning their contents.
LL_STATIC_HOOK(
    CerealNetworkStackCountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCerealDescriptorTarget),
    entt::meta_any*,
    entt::meta_any*       output,
    entt::meta_any&       destination,
    entt::meta_any const& source
) {
    int count = 0;
    // Only inspect the exact stored type; avoid reflection-based conversions.
    if (source.base().has_value<NetworkStackSerializedData>()) {
        if (auto const* data = source.try_cast<NetworkStackSerializedData>()) {
            count = data->mStackSize;
        }
    }

    auto* result = origin(output, destination, source);
    // Require the exact stored type so try_cast never needs the reflection context.
    if (destination.base().has_value<NetworkItemStackDescriptor>()) {
        if (auto* descriptor = destination.try_cast<NetworkItemStackDescriptor>()) {
            restoreStackCount(*descriptor, count);
        }
    }

    return result;
}

ll::Expected<> registerNetworkStackCountHook() {
    if (sDescriptorReadHooked) {
        return {};
    }

    using namespace ll::memory_literals;
    sDescriptorReadTarget =
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 68 03 00 00 48 8D AC 24 80 00 00 00 48 C7 85 E0 02 00 00 FE FF FF FF 48 89 D7 48 89 CE C7 85 7C 02 00 00 00 00 00 00 48 8D 95 80 02 00 00"_sig
            .resolve();
    if (!sDescriptorReadTarget) {
        return ll::makeStringError("Network stack descriptor reader signature not found");
    }

    sCerealDescriptorTarget =
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC C8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 40 FE FF FF FF 49 89 D7 48 89 CE 0F B6 42 24 3C 04 75 ?? 49 8B 47 28 48 8D 0D ?? ?? ?? ?? 48 89 4E 10 C7 46 20 5F 72 B5 48 48 C7 46 18 00 00 00 00 C6 46 24 00 48 C7 06 00 00 00 00 48 89 46 28 0F 57 C0 0F 11 46 30 E9 ?? ?? ?? ??"_sig
            .resolve();
    if (!sCerealDescriptorTarget) {
        return ll::makeStringError("Cereal network stack descriptor converter signature not found");
    }

    int const status = NetworkStackCountReadHook::hook();
    if (status != 0) {
        return ll::makeStringError(fmt::format("Failed to hook network stack descriptor reader: {}", status));
    }

    sDescriptorReadHooked = true;

    int const cerealStatus = CerealNetworkStackCountHook::hook();
    if (cerealStatus != 0) {
        NetworkStackCountReadHook::unhook();

        sDescriptorReadHooked = false;
        return ll::makeStringError(fmt::format("Failed to hook cereal stack descriptor converter: {}", cerealStatus));
    }

    sCerealDescriptorHooked = true;
    return {};
}

void unregisterNetworkStackCountHook() {
    if (sCerealDescriptorHooked) {
        CerealNetworkStackCountHook::unhook();
        sCerealDescriptorHooked = false;
    }

    if (sDescriptorReadHooked) {
        NetworkStackCountReadHook::unhook();
        sDescriptorReadHooked = false;
    }
}

} // namespace companion
