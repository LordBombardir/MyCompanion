#pragma once

class ModelPart;

namespace companion {

// The legacy skull renderer compiles cube polygons, not ModelPart::mPolyMesh.
// Materialize the loaded mesh in its bone's local space before native compilation.
bool prepareProfileWorldGeometry(ModelPart& part);

} // namespace companion
