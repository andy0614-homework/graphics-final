// c++17
// Traditional Chinese and English interface strings.
// 繁體中文與英文介面字串。
#pragma once

namespace ui {

enum class Language { Chinese, English };

enum class Text {
	Title,
	Play,
	Pause,
	Ride,
	Chase,
	Free,
	Top,
	Advanced,
	ArcLength,
	CurveType,
	Speed,
	ControlPoints,
	TrackLength,
	OrbitHint,
	AutoQuality,
	Quality,
	Lamps,
	LightLamp,
	Finale,
	StyleCartoon,
	StyleRealistic,
	StyleAscii,
	StylePencil,
	ModeStory,
	ModeShooting,
	HeroTag,
	Repelled,
	ShootHint,
	Restart,
	TrainSpeed,
	AutoSpeed,
	Comfort,
	Count
};

// Look up one string in the chosen language.
// 依語言查出字串。
const char* translate(Text key, Language language);

}  // namespace ui
