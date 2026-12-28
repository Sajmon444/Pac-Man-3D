/**
 * @file AudioManager.h
 * @brief Menedżer dźwięku oparty na miniaudio: muzyka startowa, zapętlony dźwięk chodzenia Pac-Mana
 *        oraz trzy poziomy głośności (ogólna, muzyka, efekty).
 */

#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <string>

/**
 * @class AudioManager
 * @brief Ukrywa miniaudio za prostym interfejsem (pimpl), żeby wielki nagłówek nie trafiał do reszty projektu.
 */
class AudioManager {
public:
    AudioManager();
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    /**
     * @brief Uruchamia silnik audio i wczytuje pliki z katalogu (intro.mp3, pacman_walk.wav).
     * @param audio_dir Katalog z plikami dźwiękowymi, z ukośnikiem na końcu, np. "assets/audio/".
     * @return true, jeśli silnik wystartował (brak któregoś pliku nie jest błędem krytycznym).
     */
    bool init(const std::string& audio_dir);

    /** @brief Odtwarza muzykę startową od początku (jednorazowo). */
    void play_intro();

    /** @brief Zatrzymuje muzykę startową. */
    void stop_intro();

    /**
     * @brief Włącza lub wyłącza zapętlony dźwięk chodzenia Pac-Mana.
     * @param active true, gdy Pac-Man się porusza.
     */
    void set_walk_loop(bool active);

    /** @brief Głośność ogólna (0.0 - 1.0), działa na całość dźwięku. */
    void set_master_volume(float volume);

    /** @brief Głośność muzyki (0.0 - 1.0). */
    void set_music_volume(float volume);

    /** @brief Głośność efektów dźwiękowych (0.0 - 1.0). */
    void set_sfx_volume(float volume);

private:
    struct Impl;
    Impl* impl_;
};

#endif // AUDIO_MANAGER_H
