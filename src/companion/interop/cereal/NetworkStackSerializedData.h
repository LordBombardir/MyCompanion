#pragma once

#include <mc/world/inventory/network/ItemStackNetIdVariant.h>
#include <mc/world/item/NetworkItemStackDescriptor.h>

#include <entt/core/type_info.hpp>

#include <cstdint>
#include <optional>
#include <string>

// Client 26.51.1: bind function 0x7DFDE10, conversion function 0x7EC2520.
// The name is present in the executable's entt::internal::pretty_function string.
template <>
struct cerealizer<NetworkItemStackDescriptor> {
    struct SerializedData {
        std::int16_t                         mId;
        std::uint16_t                        mStackSize;
        std::uint32_t                        mAuxValue;
        std::optional<ItemStackNetIdVariant> mNetIdVariant;
        std::uint32_t                        mBlockRuntimeId;
        std::string                          mUserDataBuffer;
    };
};

namespace companion {

using NetworkStackSerializedData = cerealizer<NetworkItemStackDescriptor>::SerializedData;

static_assert(entt::type_hash<NetworkStackSerializedData>::value() == 0xA718FA8B);

} // namespace companion
