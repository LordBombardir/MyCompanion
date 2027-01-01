#include "companion/component/behavior/Profile/ProfileHeadTransform.h"

namespace companion {

ProfileHeadTransform
ProfileHeadTransform::get(ProfileRenderSpace space, Vec3 const& position, int face, float rotation) {
    bool const held    = space == ProfileRenderSpace::Hand;
    bool const dropped = space == ProfileRenderSpace::Dropped;

    // renderSkull adds half a block in X/Z for standing heads. Dropped items
    // already supply their center, where the actor's shadow is drawn.
    return {
        dropped ? Vec3(position.x - .5f, position.y, position.z - .5f) : position,
        held || dropped ? 1 : face,
        rotation + (held ? 180.0f : 0.0f),
        // Dropped heads previously inherited the hand scale through the nested
        // hand renderer. Preserve their visible size while fixing the context.
        held || dropped ? 1.5f : 1.0f
    };
}

} // namespace companion
