#pragma once

#include <mc/client/renderer/BaseActorRenderContext.h>
#include <mc/entity/components/EditorActorPausedComponent.h>
#include <mc/world/actor/Actor.h>

namespace companion {

inline float actorFrameAlpha(BaseActorRenderContext const& context, Actor const& actor) {
    // The old SDK accessor used a complete frame for editor-paused actors.
    if (actor.getEntityContext().hasComponent<EditorActorPausedComponent>()) return 1.0f;
    return context.mFrameAlpha;
}

} // namespace companion
