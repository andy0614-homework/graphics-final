// c++17 + glm 1.0.3
// Original low-poly fliers with big googly eyes, and the hand-held weapons.
// 原創的大眼低多邊形飛行物，以及手持武器。
#pragma once

#include "render/mesh.h"

namespace render {

constexpr int CREATURE_COUNT = 4;
constexpr int WEAPON_COUNT = 4;

// Body and moving part of one enemy type (same order as core::Combat); +z is its face.
// 一種敵人的身體與活動部件（順序同 core::Combat）；+z 為臉的方向。
void buildCreature(int type, Mesh& body, Mesh& part);

// First-person hand with a weapon; x right, y up, z forward, grip at the origin.
// 第一人稱的手與武器；x 右、y 上、z 前，握把在原點。
void buildWeapon(int index, Mesh& mesh);

}  // namespace render
