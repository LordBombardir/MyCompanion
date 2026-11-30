#include "companion/interop/ScreenModelClient.h"

#include <mc/client/game/IClientInstance.h>
#include <mc/client/gui/screens/models/MinecraftScreenModel.h>
#include <mc/deps/core/utility/NonOwnerPointer.h>

#include <cstddef>

namespace companion {

LocalPlayer* getScreenLocalPlayer(MinecraftScreenModel const& model) {
    using ClientReference = Bedrock::NonOwnerPointer<IClientInstance>;
    static_assert(offsetof(ClientReference, mControlBlock) == 0);
    static_assert(offsetof(ClientReference, mPointer) == 0x10);
    static_assert(sizeof(ClientReference) == 0x18);

    // TODO: Request the correct MinecraftScreenModel::mClient offset in the SDK.
    // Client 26.60.5 checks the control block at +0x48 and reads the client at +0x58.
    constexpr std::size_t kClientReferenceOffset = 0x48;
    auto const*           bytes                  = reinterpret_cast<std::byte const*>(&model);
    auto const&           reference = *reinterpret_cast<ClientReference const*>(bytes + kClientReferenceOffset);
    auto*                 client    = reference.get();
    return client ? client->getLocalPlayer() : nullptr;
}

} // namespace companion
