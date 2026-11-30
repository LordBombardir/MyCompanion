#include "companion/component/behavior/ItemModel/ItemModelProjection.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"
#include "companion/integration/render/ItemRendererHooks.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/client/renderer/game/ItemInHandRenderer.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

namespace {
void* sTessellateAtFrameTarget = nullptr;
} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemRenderCallComponentsHook,
    ll::memory::HookPriority::Normal,
    ItemInHandRenderer,
    &ItemInHandRenderer::getRenderCallAtFrame,
    ItemRenderCall const&,
    BaseActorRenderContext& context,
    ItemStack const&        item,
    int                     frame
) {
    ItemModelProjection const model(item);

    auto const& visual = model.stack(item);
    if (model.changed()) frame = 0;

    if (auto replacement = LodestoneDisplayContext::frame(visual)) {
        frame = *replacement;
    }

    return origin(context, visual, frame);
}

LL_STATIC_HOOK(
    ItemTessellateComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTessellateAtFrameTarget),
    void,
    ItemInHandRenderer&     renderer,
    BaseActorRenderContext& context,
    Mob*                    holder,
    ItemStack const&        item,
    int                     frame
) {
    ItemModelProjection const model(item);

    auto const& visual = model.stack(item);
    if (model.changed()) frame = 0;

    if (auto replacement = LodestoneDisplayContext::frame(visual)) {
        frame = *replacement;
    }

    origin(renderer, context, holder, visual, frame);
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for ItemInHandRenderer::tessellateAtFrame.
constexpr std::array kHooks{SignatureHook::bind<ItemTessellateComponentsHook>(
    "ItemInHandRenderer::tessellateAtFrame",
    "55 41 57 41 56 56 57 53 48 83 EC 78 48 8D 6C 24 70 48 C7 45 00 FE FF FF FF 4C 89 CE 4D 89 C6 48 89 D7 48 89 CB 49 8B 41 08"_sig,
    sTessellateAtFrameTarget
)};
} // namespace

ll::Expected<> registerItemRenderCallHook() { return installSignatureHooks(kHooks); }

void unregisterItemRenderCallHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
