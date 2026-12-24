// c++17 + miniaudio 0.11.26
// Synthesis and playback.
// 合成與播放。
#include "ui/audio.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <miniaudio.h>
#include <string>

namespace ui {
namespace {

constexpr int SAMPLE_RATE = 44100;
constexpr int VOICES = 4;
constexpr int SOUND_COUNT = static_cast<int>(Sound::Count);
constexpr float ATTACK_SECONDS = 0.005f;
constexpr float MASTER_VOLUME = 0.6f;

// Cries: how near an enemy must be, and how often it shouts.
// 喊叫：敵人多近才叫、多久叫一次。
constexpr float CRY_RANGE = 24.0f;
constexpr float CRY_REPEAT = 1.5f;
constexpr float CRY_GAP = 0.22f;
constexpr int CRY_VOICES = 4;
constexpr float CRY_SECONDS = 0.9f;

// Low-passed noise plus a sliding sine, shaped by one decaying envelope.
// 低通雜訊加滑音正弦，套一個衰減包絡。
struct Recipe {
	const char* name;
	float seconds;
	float noise;
	float smooth;
	float fromPitch;
	float toPitch;
	float peak;
};

// Same order as ui::Sound. Low notes mean damage, rising notes mean success.
// 順序同 ui::Sound。低音代表受傷，上行代表成功。
const Recipe RECIPES[SOUND_COUNT] = {
    {"pistol", 0.16f, 0.8f, 0.35f, 220.0f, 70.0f, 0.30f},
    {"sniper", 0.50f, 0.9f, 0.22f, 160.0f, 40.0f, 0.42f},
    {"rifle", 0.10f, 0.8f, 0.45f, 260.0f, 90.0f, 0.22f},
    {"shovel", 0.22f, 0.7f, 0.06f, 180.0f, 110.0f, 0.22f},
    {"hit", 0.08f, 0.6f, 0.12f, 190.0f, 130.0f, 0.22f},
    {"kill", 0.26f, 0.2f, 0.10f, 523.25f, 783.99f, 0.18f},
    {"hurt", 0.35f, 0.3f, 0.08f, 196.0f, 98.0f, 0.30f},
    {"tower", 0.45f, 0.6f, 0.04f, 130.8f, 65.4f, 0.34f},
    {"reload", 0.12f, 0.5f, 0.5f, 392.0f, 523.25f, 0.16f},
    {"magin", 0.14f, 0.75f, 0.2f, 180.0f, 90.0f, 0.34f},
    {"rack", 0.20f, 0.85f, 0.55f, 330.0f, 140.0f, 0.28f},
};

std::vector<float> synthesise(const Recipe& recipe) {
	const int count = static_cast<int>(recipe.seconds * SAMPLE_RATE);
	std::vector<float> samples(static_cast<size_t>(count), 0.0f);
	float filtered = 0.0f;
	float phase = 0.0f;
	unsigned int seed = 12345;
	for (int i = 0; i < count; ++i) {
		const float done = static_cast<float>(i) / count;
		const float time = static_cast<float>(i) / SAMPLE_RATE;
		seed = seed * 1664525u + 1013904223u;
		const float white = static_cast<float>(seed >> 16) / 32768.0f - 1.0f;
		filtered += (white - filtered) * recipe.smooth;
		phase += 6.2831853f * (recipe.fromPitch + (recipe.toPitch - recipe.fromPitch) * done) /
		         SAMPLE_RATE;
		const float attack = std::min(time / ATTACK_SECONDS, 1.0f);
		const float fade = (1.0f - done) * (1.0f - done) * (1.0f - done);
		const float mixed =
		    filtered * recipe.noise * 2.0f + std::sin(phase) * (1.0f - recipe.noise * 0.5f);
		samples[static_cast<size_t>(i)] =
		    std::clamp(mixed, -1.0f, 1.0f) * attack * fade * recipe.peak;
	}
	return samples;
}

// Three shouted "ah" syllables: harmonics shaped by the vowel's two formants.
// 三聲「啊」：依母音的兩個共振峰調整泛音。
// Muffled keeps less treble, for enemies behind the player.
// muffled 版高頻較少，用於玩家背後的敵人。
std::vector<float> synthesiseCry(bool isMuffled) {
	const int count = static_cast<int>(CRY_SECONDS * SAMPLE_RATE);
	std::vector<float> samples(static_cast<size_t>(count), 0.0f);
	float phase = 0.0f;
	float filtered = 0.0f;
	for (int i = 0; i < count; ++i) {
		const float time = static_cast<float>(i) / SAMPLE_RATE;
		const float done = static_cast<float>(i) / count;
		const float pitch = 430.0f - 90.0f * done + 14.0f * std::sin(time * 38.0f);
		phase += 6.2831853f * pitch / SAMPLE_RATE;
		float voice = 0.0f;
		for (int k = 1; k <= 10; ++k) {
			const float low = (k * pitch - 850.0f) / 260.0f;
			const float high = (k * pitch - 1250.0f) / 320.0f;
			const float weight = std::exp(-low * low) + 0.6f * std::exp(-high * high) + 0.12f / k;
			voice += std::sin(phase * k) * weight;
		}
		float smooth = 1.0f;
		if (isMuffled) {
			smooth = 0.08f;
		}
		filtered += (voice - filtered) * smooth;
		const float syllable = std::fmod(time, 0.3f) / 0.3f;
		const float shape = std::sin(3.14159265f * std::min(syllable / 0.85f, 1.0f));
		samples[static_cast<size_t>(i)] =
		    std::clamp(filtered * 0.22f, -1.0f, 1.0f) * shape * (1.0f - done * 0.4f);
	}
	return samples;
}

struct Voice {
	ma_audio_buffer buffer;
	ma_sound sound;
	bool isReady = false;
};

}  // namespace

struct Audio::Device {
	ma_engine engine;
	std::vector<float> samples[SOUND_COUNT];
	Voice voices[SOUND_COUNT][VOICES];
	int next[SOUND_COUNT] = {};
	bool isOpen = false;

	// Positional voices: index 0 is clear, 1 muffled.
	// 有方位的聲道：0 清晰、1 悶。
	std::vector<float> crySamples[2];
	Voice cries[2][CRY_VOICES];
	int crySpeaker[2][CRY_VOICES] = {};
	int nextCry = 0;
	float cryGap = 0.0f;
	std::map<int, float> cryWait;

	// Prepare one playable copy of a sound.
	// 準備一個可播放的聲道。
	void load(int index, Voice& voice, const std::filesystem::path& file) {
		if (std::filesystem::exists(file)) {
			voice.isReady = ma_sound_init_from_file_w(&engine, file.wstring().c_str(), 0, nullptr,
			                                          nullptr, &voice.sound) == MA_SUCCESS;
			return;
		}
		loadSamples(samples[index], voice);
	}

	void loadSamples(const std::vector<float>& source, Voice& voice) {
		ma_audio_buffer_config config =
		    ma_audio_buffer_config_init(ma_format_f32, 1, source.size(), source.data(), nullptr);
		config.sampleRate = SAMPLE_RATE;
		if (ma_audio_buffer_init(&config, &voice.buffer) != MA_SUCCESS) {
			return;
		}
		voice.isReady = ma_sound_init_from_data_source(&engine, &voice.buffer, 0, nullptr,
		                                               &voice.sound) == MA_SUCCESS;
	}
};

Audio::Audio() = default;

Audio::~Audio() {
	if (device == nullptr || !device->isOpen) {
		return;
	}
	for (int i = 0; i < SOUND_COUNT; ++i) {
		for (Voice& voice : device->voices[i]) {
			if (voice.isReady) {
				ma_sound_uninit(&voice.sound);
			}
		}
	}
	for (int kind = 0; kind < 2; ++kind) {
		for (Voice& voice : device->cries[kind]) {
			if (voice.isReady) {
				ma_sound_uninit(&voice.sound);
			}
		}
	}
	ma_engine_uninit(&device->engine);
}

bool Audio::init(const std::filesystem::path& assets) {
	device = std::make_unique<Device>();
	if (ma_engine_init(nullptr, &device->engine) != MA_SUCCESS) {
		LOG_WARN("no audio device, running without sound");
		return false;
	}
	device->isOpen = true;
	ma_engine_set_volume(&device->engine, MASTER_VOLUME);
	for (int i = 0; i < SOUND_COUNT; ++i) {
		device->samples[i] = synthesise(RECIPES[i]);
		const std::filesystem::path file =
		    assets / "sounds" / (std::string(RECIPES[i].name) + ".wav");
		for (Voice& voice : device->voices[i]) {
			device->load(i, voice, file);
			// Only cries have a position in the world.
			// 只有喊叫聲有方位。
			if (voice.isReady) {
				ma_sound_set_spatialization_enabled(&voice.sound, MA_FALSE);
			}
		}
	}
	for (int kind = 0; kind < 2; ++kind) {
		device->crySamples[kind] = synthesiseCry(kind == 1);
		for (Voice& voice : device->cries[kind]) {
			device->loadSamples(device->crySamples[kind], voice);
			if (voice.isReady) {
				ma_sound_set_min_distance(&voice.sound, 8.0f);
				ma_sound_set_rolloff(&voice.sound, 0.6f);
			}
		}
	}
	return true;
}

void Audio::play(Sound sound) {
	if (muted || device == nullptr || !device->isOpen) {
		return;
	}
	const int index = static_cast<int>(sound);
	Voice& voice = device->voices[index][device->next[index]];
	device->next[index] = (device->next[index] + 1) % VOICES;
	if (!voice.isReady) {
		return;
	}
	ma_sound_seek_to_pcm_frame(&voice.sound, 0);
	ma_sound_start(&voice.sound);
}

void Audio::playEvents(const std::vector<core::CombatEvent>& events) {
	for (const core::CombatEvent& event : events) {
		if (event.kind == core::CombatEventKind::Shot) {
			play(static_cast<Sound>(event.type));
		} else if (event.kind == core::CombatEventKind::Hit) {
			play(Sound::Hit);
		} else if (event.kind == core::CombatEventKind::Kill) {
			play(Sound::Kill);
		} else if (event.kind == core::CombatEventKind::HeroHit) {
			play(Sound::Hurt);
		} else if (event.kind == core::CombatEventKind::TowerHit) {
			play(Sound::Tower);
		} else if (event.kind == core::CombatEventKind::Reload) {
			play(Sound::Reload);
		} else {
			play(Sound::Tower);
		}
	}
}

void Audio::update(const core::Game& game, const render::View& view, float seconds) {
	if (muted || device == nullptr || !device->isOpen || game.mode() != core::GameMode::Shooting) {
		return;
	}
	updateReload(game.combat());
	updateCries(game, view, seconds);
}

// Magazine in at 68 % of the reload, slide at 84 %, as in the animation.
// 換彈進度 68% 插彈匣、84% 拉滑套，對應動畫。
void Audio::updateReload(const core::Combat& fight) {
	float progress = 0.0f;
	if (fight.reloadLeft() > 0.0f) {
		progress = 1.0f - fight.reloadLeft() / fight.weapons()[fight.weaponIndex()].reloadSeconds;
	}
	if (reloadProgress < 0.68f && progress >= 0.68f) {
		play(Sound::MagIn);
	}
	if (reloadProgress < 0.84f && progress >= 0.84f) {
		play(Sound::Rack);
	}
	reloadProgress = progress;
}

void Audio::updateCries(const core::Game& game, const render::View& view, float seconds) {
	// The listener stays at the origin, facing the way the player looks.
	// 聽者固定在原點，面向玩家視線。
	const glm::vec3 forward = glm::normalize(view.target - view.eye);
	ma_engine_listener_set_direction(&device->engine, 0, forward.x, forward.y, forward.z);
	ma_engine_listener_set_world_up(&device->engine, 0, 0.0f, 1.0f, 0.0f);
	device->cryGap -= seconds;
	for (auto& wait : device->cryWait) {
		wait.second -= seconds;
	}
	for (const core::Enemy& enemy : game.combat().enemies()) {
		const glm::vec3 offset = enemy.position - view.eye;
		// Keep playing cries attached to their enemy.
		// 正在播放的喊叫跟著敵人移動。
		for (int kind = 0; kind < 2; ++kind) {
			for (int i = 0; i < CRY_VOICES; ++i) {
				if (device->crySpeaker[kind][i] == enemy.id && device->cries[kind][i].isReady) {
					ma_sound_set_position(&device->cries[kind][i].sound, offset.x, offset.y,
					                      offset.z);
				}
			}
		}
		float range = CRY_RANGE;
		if (enemy.type == core::BOSS_TYPE) {
			range = CRY_RANGE * 2.0f;
		}
		if (glm::length(offset) > range || device->cryGap > 0.0f ||
		    device->cryWait[enemy.id] > 0.0f) {
			continue;
		}
		int kind = 0;
		if (glm::dot(glm::normalize(offset), forward) < 0.0f) {
			kind = 1;
		}
		const int slot = device->nextCry;
		device->nextCry = (slot + 1) % CRY_VOICES;
		Voice& voice = device->cries[kind][slot];
		if (!voice.isReady) {
			continue;
		}
		float pitch = 0.85f + 0.07f * (enemy.id % 6);
		if (enemy.type == core::BOSS_TYPE) {
			pitch = 0.5f;
		}
		device->crySpeaker[kind][slot] = enemy.id;
		ma_sound_set_pitch(&voice.sound, pitch);
		ma_sound_set_position(&voice.sound, offset.x, offset.y, offset.z);
		ma_sound_seek_to_pcm_frame(&voice.sound, 0);
		ma_sound_start(&voice.sound);
		device->cryGap = CRY_GAP;
		device->cryWait[enemy.id] = CRY_REPEAT;
	}
}

void Audio::toggleMute() {
	muted = !muted;
}

bool Audio::isMuted() const {
	return muted;
}

}  // namespace ui
