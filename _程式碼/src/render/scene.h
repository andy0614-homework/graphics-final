// c++17 + glm 1.0.3
// Procedural models: islands, lighthouse, track and train car.
// 程式生成模型：島嶼、燈塔、軌道與車廂。
#pragma once

#include "core/fork.h"
#include "core/track.h"
#include "render/mesh.h"

namespace render {

// Islands, sea floor, lighthouse, lamps and trees.
// 島嶼、海床、燈塔、路燈與樹。
void buildScenery(Mesh& mesh);

// Extra decoration shown on stronger computers; layer is 0, 1 or 2.
// 效能較好的電腦才顯示的裝飾；layer 為 0、1、2。
void buildDetail(Mesh& mesh, int layer);

// Sea lamp on a long post; the origin is the lamp head.
// 長柱上的海燈；原點在燈頭。
void buildSeaLamp(Mesh& mesh, bool isLit);

// Lighthouse lantern and its two light beams; the origin is the lantern.
// 燈塔燈室與兩道光束；原點在燈室。
void buildBeacon(Mesh& lantern, Mesh& beams);

// Rails, ties and supports along the curve.
// 沿曲線的鐵軌、枕木與支架。
// Pieces between blownStart and blownEnd are left out (negative: none).
// blownStart 到 blownEnd 之間不鋪軌（負值代表沒有）。
// The split stretch of a fork is replaced by its two branches.
// 岔路路段改畫成兩條支線。
void buildTrack(Mesh& mesh, const core::Track& track, float blownStart, float blownEnd,
                const core::Fork& fork);

// Sign beside one branch: yellow bolt for the fuse box, green rounds for ammunition.
// 支線旁的指示牌：黃色閃電是電箱，綠色子彈是彈藥。
void buildForkSign(Mesh& mesh, bool isFault);

// The lighthouse fuse box with a red or green lamp on top.
// 燈塔電箱，頂燈紅色代表故障、綠色代表修好。
void buildFuseBox(Mesh& mesh, bool isFixed);

// Ammunition box beside the other branch.
// 另一條支線旁的彈藥箱。
void buildAmmoCrate(Mesh& mesh);

// A low wooden beam on two posts, centred on the rail origin.
// 兩根柱子撐著的低木樑，以軌道原點為中心。
void buildBeam(Mesh& mesh);

// One seat of the car; the four parts together look like one long car.
// 車廂的一個座位段；四段接起來是一台長車。
enum class CarPart { Front, Middle, Back };

// One seat section in local space, +z is forward.
// 區域座標的一段座位，+z 為車頭方向。
void buildCar(Mesh& mesh, CarPart part);

// The main character, kept separate so the ride view can hide it.
// 主角單獨成網格，車頭視角時可隱藏。
void buildHero(Mesh& mesh);

}  // namespace render
