#pragma once

class SkeletonHeadModel;

namespace companion {

// GUI materials have no depth test. Bake the static head hierarchy and order
// its faces back to front, including faces belonging to the same bone.
bool prepareProfileGuiGeometry(SkeletonHeadModel& model);

} // namespace companion
