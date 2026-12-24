// c++17 + glm 1.0.3
// Original low-poly fliers with big googly eyes, and the hand-held weapons.
// 原創的大眼低多邊形飛行物，以及手持武器。
#pragma once

#include "render/mesh.h"

namespace render {

constexpr int CREATURE_COUNT = 11;
constexpr int WEAPON_COUNT = 4;

// Body and moving part of one enemy type (same order as core::Combat); +z is its face.
// 一種敵人的身體與活動部件（順序同 core::Combat）；+z 為臉的方向。
void buildCreature(int type, Mesh& body, Mesh& part);

// A held weapon split into the parts that move while reloading.
// 手持武器拆成換彈時會動的部件。
struct WeaponMesh {
	// Right hand and frame.
	// 右手與槍身。
	Mesh body;
	Mesh magazine;
	// Pistol slide, rifle handle or sniper bolt.
	// 手槍滑套、步槍拉柄或狙擊槍栓。
	Mesh slide;
};

// x right, y up, z forward, grip at the origin.
// x 右、y 上、z 前，握把在原點。
void buildWeapon(int index, WeaponMesh& weapon);

// The other hand, shown while it brings the new magazine.
// 另一隻手，換彈匣時出現。
void buildSupportHand(Mesh& mesh);

// A person lying on a towel on the beach.
// 躺在沙灘浴巾上的遊客。
void buildPerson(Mesh& mesh, int index);

// A person treading water; only head, shoulders and arms show.
// 踩水的泳客，只露出頭、肩與手。
void buildSwimmer(Mesh& mesh, int index);

}  // namespace render
