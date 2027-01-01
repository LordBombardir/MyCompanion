#include "companion/component/behavior/MaxStackSize/StackRequestReadGuard.h"

#include <ll/api/memory/Hook.h>

#include <mc/network/packet/ItemStackRequestPacket.h>

namespace companion {

// Restrict the custom cereal amount range to stack request decoding.
LL_AUTO_TYPE_INSTANCE_HOOK(
    StackRequestPacketReadHook,
    ll::memory::HookPriority::Normal,
    ItemStackRequestPacket,
    &ItemStackRequestPacket::$read,
    Bedrock::Result<void>,
    ReadOnlyBinaryStream&        stream,
    cereal::ReflectionCtx const& context
) {
    StackRequestReadGuard const guard;
    return origin(stream, context);
}

} // namespace companion
