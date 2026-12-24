// c++17 + miniaudio 0.11.26
// Sound effects: synthesised in code, replaceable by WAV files.
// 音效：程式合成，可用 WAV 檔覆蓋。
#pragma once

#include "core/game.h"
#include "render/renderer.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace ui {

// The first four match the weapon order in core::Combat.
// 前四個順序同 core::Combat 的武器。
enum class Sound {
	Pistol,
	Sniper,
	Rifle,
	Shovel,
	Hit,
	Kill,
	Hurt,
	Tower,
	Reload,
	MagIn,
	Rack,
	Explosion,
	Jump,
	Combo,
	Count
};

class Audio {
public:
	Audio();
	~Audio();

	// Open the device; assets/sounds/<name>.wav replaces a synthesised sound.
	// 開啟音訊裝置；assets/sounds/<名稱>.wav 會取代合成音。
	bool init(const std::filesystem::path& assets);

	void play(Sound sound);
	void playEvents(const std::vector<core::CombatEvent>& events);

	// Once per frame: enemies cry from their direction, and reload clicks follow
	// the animation.
	// 每幀呼叫：敵人從所在方向喊叫，換彈音跟著動畫。
	void update(const core::Game& game, const render::View& view, float seconds);
	void toggleMute();
	bool isMuted() const;

private:
	void updateReload(const core::Combat& fight);
	void updateCries(const core::Game& game, const render::View& view, float seconds);

	struct Device;
	std::unique_ptr<Device> device;
	bool muted = false;
	float reloadProgress = 0.0f;
};

}  // namespace ui
