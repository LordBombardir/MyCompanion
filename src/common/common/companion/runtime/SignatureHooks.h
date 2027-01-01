#pragma once

#include <ll/api/Expected.h>
#include <ll/api/memory/Signature.h>

#include <span>
#include <string_view>

namespace companion {

struct SignatureHook {
    std::string_view          mName;
    ll::memory::SignatureView mSignature;
    void*&                    mTarget;
    int (*mInstall)();
    bool (*mRemove)();

    template <class Hook>
    static constexpr SignatureHook bind(std::string_view name, ll::memory::SignatureView signature, void*& target) {
        return {name, signature, target, [] { return Hook::hook(); }, [] { return Hook::unhook(); }};
    }
};

[[nodiscard]] ll::Expected<> installSignatureHooks(std::span<SignatureHook const> hooks);
[[nodiscard]] bool           removeSignatureHooks(std::span<SignatureHook const> hooks);

} // namespace companion
