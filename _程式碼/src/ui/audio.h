// c++17 + miniaudio 0.11.26
// Sound effects: synthesised in code, replaceable by WAV files.
// 音效：程式合成，可用 WAV 檔覆蓋。
#pragma once

#include "core/combat.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace ui {

// The first four match the weapon order in core::Combat.
// 前四個順序同 core::Combat 的武器。
enum class Sound { Pistol, Sniper, Rifle, Shovel, Hit, Kill, Hurt, Tower, Reload, Count };

class Audio {
public:
	Audio();
	~Audio();

	// Open the device; assets/sounds/<name>.wav replaces a synthesised sound.
	// 開啟音訊裝置；assets/sounds/<名稱>.wav 會取代合成音。
	bool init(const std::filesystem::path& assets);

	void play(Sound sound);
	void playEvents(const std::vector<core::CombatEvent>& events);
	void toggleMute();
	bool isMuted() const;

private:
	struct Device;
	std::unique_ptr<Device> device;
	bool muted = false;
};

}  // namespace ui
