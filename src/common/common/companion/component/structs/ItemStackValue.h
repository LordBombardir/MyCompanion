#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/world/item/ItemStack.h>

#include <string>

namespace companion {

/**
 * @brief Component item-stack value using Bedrock item IDs and normalized nested components.
 */
struct ItemStackValue {
    std::string mId;
    int         mCount = 1;
    int         mData  = 0;
    CompoundTag mComponents;

    MYCOMPANION_NDAPI CompoundTag toNbt() const;
    MYCOMPANION_NDAPI ll::Expected<ItemStack> createStack() const;
    MYCOMPANION_NDAPI ll::Expected<CompoundTag> toBedrockNbt() const;

    /// Validates user input, normalizes each nested component and verifies the native item/count.
    MYCOMPANION_NDAPI static ll::Expected<ItemStackValue> parse(CompoundTagVariant const& raw);

    /// Reads a value produced by parse(); nested component payloads are already normalized.
    MYCOMPANION_NDAPI static ll::Expected<ItemStackValue> readNormalized(CompoundTagVariant const& raw);
};

} // namespace companion
