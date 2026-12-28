/**
 * @file AudioManager.cpp
 * @brief Implementacja AudioManager na bazie biblioteki miniaudio.
 */

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "audio/AudioManager.h"
#include <iostream>

struct AudioManager::Impl {
    ma_engine engine;
    ma_sound_group music_group;
    ma_sound_group sfx_group;
    ma_sound intro;
    ma_sound walk;
    bool engine_ok = false;
    bool groups_ok = false;
    bool intro_ok = false;
    bool walk_ok = false;
};

AudioManager::AudioManager() : impl_(new Impl()) {
}

AudioManager::~AudioManager() {
    if (impl_->walk_ok) {
        ma_sound_uninit(&impl_->walk);
    }
    if (impl_->intro_ok) {
        ma_sound_uninit(&impl_->intro);
    }
    if (impl_->groups_ok) {
        ma_sound_group_uninit(&impl_->music_group);
        ma_sound_group_uninit(&impl_->sfx_group);
    }
    if (impl_->engine_ok) {
        ma_engine_uninit(&impl_->engine);
    }
    delete impl_;
}

bool AudioManager::init(const std::string& audio_dir) {
    if (ma_engine_init(nullptr, &impl_->engine) != MA_SUCCESS) {
        std::cerr << "[AUDIO] Nie udalo sie uruchomic silnika audio.\n";
        return false;
    }
    impl_->engine_ok = true;

    if (ma_sound_group_init(&impl_->engine, 0, nullptr, &impl_->music_group) != MA_SUCCESS) {
        std::cerr << "[AUDIO] Nie udalo sie utworzyc grupy muzyki.\n";
        return true;
    }
    if (ma_sound_group_init(&impl_->engine, 0, nullptr, &impl_->sfx_group) != MA_SUCCESS) {
        ma_sound_group_uninit(&impl_->music_group);
        std::cerr << "[AUDIO] Nie udalo sie utworzyc grupy efektow.\n";
        return true;
    }
    impl_->groups_ok = true;

    const std::string intro_path = audio_dir + "intro.mp3";
    if (ma_sound_init_from_file(&impl_->engine, intro_path.c_str(), 0, &impl_->music_group, nullptr, &impl_->intro) == MA_SUCCESS) {
        impl_->intro_ok = true;
    } else {
        std::cerr << "[AUDIO] Brak pliku lub zly format: " << intro_path << "\n";
    }

    const std::string walk_path = audio_dir + "pacman_walk.wav";
    if (ma_sound_init_from_file(&impl_->engine, walk_path.c_str(), 0, &impl_->sfx_group, nullptr, &impl_->walk) == MA_SUCCESS) {
        ma_sound_set_looping(&impl_->walk, MA_TRUE);
        impl_->walk_ok = true;
    } else {
        std::cerr << "[AUDIO] Brak pliku lub zly format: " << walk_path << "\n";
    }

    return true;
}

void AudioManager::play_intro() {
    if (!impl_->intro_ok) {
        return;
    }
    ma_sound_seek_to_pcm_frame(&impl_->intro, 0);
    ma_sound_start(&impl_->intro);
}

void AudioManager::stop_intro() {
    if (!impl_->intro_ok) {
        return;
    }
    ma_sound_stop(&impl_->intro);
}

void AudioManager::set_walk_loop(bool active) {
    if (!impl_->walk_ok) {
        return;
    }
    const bool playing = ma_sound_is_playing(&impl_->walk) == MA_TRUE;
    if (active && !playing) {
        ma_sound_start(&impl_->walk);
    } else if (!active && playing) {
        ma_sound_stop(&impl_->walk);
    }
}

void AudioManager::set_master_volume(float volume) {
    if (impl_->engine_ok) {
        ma_engine_set_volume(&impl_->engine, volume);
    }
}

void AudioManager::set_music_volume(float volume) {
    if (impl_->groups_ok) {
        ma_sound_group_set_volume(&impl_->music_group, volume);
    }
}

void AudioManager::set_sfx_volume(float volume) {
    if (impl_->groups_ok) {
        ma_sound_group_set_volume(&impl_->sfx_group, volume);
    }
}
