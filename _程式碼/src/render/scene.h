// c++17 + glm 1.0.3
// Procedural models: islands, lighthouse, track and train car.
// 程式生成模型：島嶼、燈塔、軌道與車廂。
#pragma once

#include "core/track.h"
#include "render/mesh.h"

namespace render {

// Islands, sea floor, lighthouse, lamps and trees.
// 島嶼、海床、燈塔、路燈與樹。
void buildScenery(Mesh& mesh);

// Extra decoration shown on stronger computers; layer is 0, 1 or 2.
// 效能較好的電腦才顯示的裝飾；layer 為 0、1、2。
void buildDetail(Mesh& mesh, int layer);

// Rails, ties and supports along the curve.
// 沿曲線的鐵軌、枕木與支架。
void buildTrack(Mesh& mesh, const core::Track& track);

// One train car in local space, +z is forward.
// 區域座標的一節車廂，+z 為車頭方向。
void buildCar(Mesh& mesh, bool isHead);

}  // namespace render
