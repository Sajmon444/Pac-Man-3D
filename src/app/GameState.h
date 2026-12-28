/**
 * @file GameState.h
 * @brief Definicje stanów gry, opcji menu oraz prostokątów UI.
 */

#ifndef GAME_STATE_H
#define GAME_STATE_H

enum class GameState {
    MENU,
    OPTIONS,
    PLAYING
};

enum class MenuOption {
    START = 0,
    OPTIONS = 1,
    EXIT = 2
};

enum class OptionsOption {
    DISPLAY_MODE = 0,
    MASTER_VOLUME = 1,
    SFX_VOLUME = 2,
    MUSIC_VOLUME = 3,
    BACK = 4
};
constexpr int kOptionsItemCount =5;

struct UiRect {
    float cx;
    float cy;
    float w;
    float h;
};

#endif // GAME_STATE_H
