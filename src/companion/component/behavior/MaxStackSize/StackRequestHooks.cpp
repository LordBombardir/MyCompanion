#include "companion/component/behavior/MaxStackSize/StackRequestReadGuard.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>

#include <mc/network/packet/ItemStackRequestPacket.h>

#include <array>

namespace companion {
namespace {
void* sReadTarget = nullptr;
}

// Restrict the custom cereal amount range to stack request decoding.
// Win64 puts the result storage after the member receiver.
LL_STATIC_HOOK(
    StackRequestPacketReadHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sReadTarget),
    Bedrock::Result<void>*,
    ItemStackRequestPacket&      packet,
    Bedrock::Result<void>*       result,
    ReadOnlyBinaryStream&        stream,
    cereal::ReflectionCtx const& context
) {
    StackRequestReadGuard const guard;
    return origin(packet, result, stream, context);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for ItemStackRequestPacket::read. Its indirect call
// displacement distinguishes this entry from other packets with the same preamble.
constexpr std::array kHooks{SignatureHook::bind<StackRequestPacketReadHook>(
    "ItemStackRequestPacket::read",
#ifdef LL_PLAT_C
    "55 41 56 56 57 53 48 81 EC 70 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 E0 00 00 00 48 C7 85 D8 00 00 00 FE FF FF FF 4C 89 C7 48 89 D6 48 8B 01 48 8B 80 80 00 00 00 48 8D 55 48 FF 15 1F 77 F8 0C"_sig,
#else
    "55 41 56 56 57 53 48 81 EC 70 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 E0 00 00 00 48 C7 85 D8 00 00 00 FE FF FF FF 4C 89 C7 48 89 D6 48 8B 01 48 8B 80 80 00 00 00 48 8D 55 48 FF 15 6F 1D 7F 07"_sig,
#endif
    sReadTarget
)};
} // namespace

ll::Expected<> registerStackRequestReadHook() { return installSignatureHooks(kHooks); }
void           unregisterStackRequestReadHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
