#include "companion/interop/NativeInstantBuff.h"

#include "companion/interop/NativeMember.h"
#include "companion/interop/X64RipRelative.h"

#include <ll/api/memory/Signature.h>
#include <mc/world/attribute/AttributeInstance.h>
#include <mc/world/attribute/AttributeModificationContext.h>
#include <mc/world/attribute/InstantaneousAttributeBuff.h>

#include <cstddef>
#include <cstring>
#include <memory>

namespace companion {
namespace {

struct BuffApi {
    using Construct = AttributeBuff* (*)(void*, float, int, AttributeBuffType);
    using Add       = std::optional<float> (AttributeInstance::*)(AttributeBuff const&, AttributeModificationContext);
    using Destroy   = void* (*)(AttributeBuff*, unsigned);

    Construct    mConstruct;
    Add          mAdd;
    void* const* mInstantVftable;
};

BuffApi resolveBuffApi() {
    using namespace ll::memory_literals;

    // TODO: Request MCAPI for the AttributeBuff constructor, instantaneous
    // buff initialization and AttributeInstance::addBuff.
    auto* construct =
        "55 56 57 48 83 EC 70 48 8D 6C 24 70 48 C7 45 F8 FE FF FF FF 48 8D 05 ?? ?? ?? ?? 48 89 01"_sig.resolve();
    auto*       add = "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 48 0F 29 74 24 30 4C 89 CB 4D 89 C7"_sig.resolve();
    auto const* lea =
        "48 8D 05 ?? ?? ?? ?? 48 89 45 A0 48 8D 55 18 48 89 F9 49 89 F0 49 89 D9 E8 ?? ?? ?? ??"_sig.resolve();
    return {
        reinterpret_cast<BuffApi::Construct>(construct),
        add ? nativeMember<BuffApi::Add>(add) : nullptr,
        lea ? reinterpret_cast<void* const*>(ripRelativeAddress(lea)) : nullptr,
    };
}

} // namespace

std::optional<float> addInstantBuff(
    AttributeInstance&           instance,
    AttributeModificationContext context,
    float                        amount,
    AttributeBuffType            type
) {
    static auto const api = resolveBuffApi();
    if (!api.mConstruct || !api.mAdd || !api.mInstantVftable) return std::nullopt;

    // Actor::heal, Player::eat and the native totem construct the AttributeBuff
    // in place and set the same InstantaneousAttributeBuff vftable before adding it.
    static_assert(sizeof(InstantaneousAttributeBuff) == 0x78);
    alignas(InstantaneousAttributeBuff) std::byte storage[sizeof(InstantaneousAttributeBuff)];
    auto*                                         buff = api.mConstruct(storage, amount, 2, type);
    std::memcpy(storage, &api.mInstantVftable, sizeof(api.mInstantVftable));
    auto const destroy = reinterpret_cast<BuffApi::Destroy>(api.mInstantVftable[0]);
    auto       deleter = [destroy](AttributeBuff* value) { (void)destroy(value, 0); };
    std::unique_ptr<AttributeBuff, decltype(deleter)> const lifetime(buff, deleter);
    return (instance.*api.mAdd)(*buff, context);
}

} // namespace companion
