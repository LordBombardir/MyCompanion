#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/Profile/ProfileDroppedShadow.h"
#include "companion/integration/render/ItemRendererHooks.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorType.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

namespace {
void* sShadowRadiusTarget = nullptr;
} // namespace

LL_STATIC_HOOK(
    ItemComponentsShadowHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sShadowRadiusTarget),
    float,
    Actor const& actor
) {
    float const radius = origin(actor);
    if (!actor.isType(ActorType::ItemEntity)) {
        return radius;
    }

    auto const&  stack = static_cast<ItemActor const&>(actor).mItem.get();

    ItemModelProjection const model(stack);
    return ProfileDroppedShadow::radius(model.stack(stack), radius);
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for Actor::getShadowRadius.
constexpr std::array kHooks{SignatureHook::bind<ItemComponentsShadowHook>(
    "Actor::getShadowRadius",
    "48 8B 81 48 02 00 00 F3 0F 10 40 18 C3 CC CC CC 0F B6 81 89 02 00 00 34 01"_sig,
    sShadowRadiusTarget
)};
} // namespace

ll::Expected<> registerActorShadowHook() { return installSignatureHooks(kHooks); }

void unregisterActorShadowHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
