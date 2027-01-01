#include "companion/runtime/SignatureHooks.h"

#include "companion/Main.h"

#include <fmt/format.h>

namespace companion {

bool removeSignatureHooks(std::span<SignatureHook const> hooks) {
    bool removed = true;
    for (auto it = hooks.rbegin(); it != hooks.rend(); ++it) {
        if (!it->mTarget) continue;

        if (it->mRemove()) it->mTarget = nullptr;
        else removed = false;
    }

    return removed;
}

ll::Expected<> installSignatureHooks(std::span<SignatureHook const> hooks) {
    if (!removeSignatureHooks(hooks)) return ll::makeStringError("Could not remove previous signature hooks");

    for (auto const& hook : hooks) {
        hook.mTarget = hook.mSignature.resolve();
        if (!hook.mTarget || hook.mInstall() != 0) {
            hook.mTarget = nullptr;
            if (!removeSignatureHooks(hooks)) {
                Main::getInstance().getSelf().getLogger().warn(
                    "Could not roll back signature hooks after failing to hook {}",
                    hook.mName
                );
            }

            return ll::makeStringError(fmt::format("Could not hook {}", hook.mName));
        }
    }

    return {};
}

} // namespace companion
