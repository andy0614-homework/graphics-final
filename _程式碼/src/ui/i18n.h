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
	ShootHint,
	Level,
	PhaseRush,
	PhaseDefend,
	PhaseCleared,
	Lighthouse,
	Health,
	Remaining,
	Killed,
	Headshot,
	Streak,
	ClickToAim,
	NewTrack,
	Reloading,
	Mute,
	Restart,
	TrainSpeed,
	AutoSpeed,
	Comfort,
	PointIndex,
	PointPosition,
	AddPoint,
	RemovePoint,
	SaveTrack,
	LoadTrack,
	EditHint,
	TrackSaved,
	TrackLoaded,
	TrackFailed,
	Melee,
	DirectionAhead,
	DirectionBehind,
	DirectionLeft,
	DirectionRight,
	People,
	BeachAttacked,
	JumpPrompt,
	DuckPrompt,
	JumpGood,
	JumpMiss,
	RailBlown,
	Combo,
	Count
};

// Look up one string in the chosen language.
// 依語言查出字串。
const char* translate(Text key, Language language);

}  // namespace ui
