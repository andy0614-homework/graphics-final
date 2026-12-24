// c++17 + miniaudio 0.11.26
// Synthesis and playback.
// 合成與播放。
#include "ui/audio.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <miniaudio.h>
#include <string>

namespace ui {
namespace {

constexpr int SAMPLE_RATE = 44100;
constexpr int VOICES = 4;
constexpr int SOUND_COUNT = static_cast<int>(Sound::Count);
constexpr float ATTACK_SECONDS = 0.005f;
constexpr float MASTER_VOLUME = 0.6f;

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

	// Prepare one playable copy of a sound.
	// 準備一個可播放的聲道。
	void load(int index, Voice& voice, const std::filesystem::path& file) {
		if (std::filesystem::exists(file)) {
			voice.isReady = ma_sound_init_from_file_w(&engine, file.wstring().c_str(), 0, nullptr,
			                                          nullptr, &voice.sound) == MA_SUCCESS;
			return;
		}
		ma_audio_buffer_config config = ma_audio_buffer_config_init(
		    ma_format_f32, 1, samples[index].size(), samples[index].data(), nullptr);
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
		} else {
			play(Sound::Reload);
		}
	}
}

void Audio::toggleMute() {
	muted = !muted;
}

bool Audio::isMuted() const {
	return muted;
}

}  // namespace ui
