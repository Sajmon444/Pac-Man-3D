/**
 * @file App.h
 * @brief Główna klasa aplikacji zarządzająca oknem GLFW, stanami gry, wejściem oraz pętlą renderowania.
 */

#ifndef APP_H
#define APP_H

#include "app/GameState.h"
#include "audio/AudioManager.h"
#include "audio/AudioSettings.h"
#include "game/MazeScene.h"

struct GLFWwindow;

/**
 * @class App
 * @brief Hermetyzuje inicjalizację okna, obsługę zdarzeń wejścia i główną pętlę gry.
 */
class App {
public:
    App();
    ~App();

    /**
     * @brief Inicjalizuje GLFW, okno OpenGL oraz GLAD i uruchamia główną pętlę gry.
     * @return Kod wyjścia aplikacji (0 przy powodzeniu, -1 przy błędzie inicjalizacji).
     */
    int run();

private:
    GLFWwindow* window_;
    GameState current_state_;
    MenuOption selected_option_;
    OptionsOption selected_options_item_;

    bool key_up_pressed_;
    bool key_down_pressed_;
    bool key_left_pressed_;
    bool key_right_pressed_;
    bool key_enter_pressed_;
    bool key_escape_pressed_;

    bool is_fullscreen_;
    int saved_win_x_;
    int saved_win_y_;
    int saved_win_w_;
    int saved_win_h_;

    int player_lives_;
    int player_score_;

    MazeScene* maze_scene_;
    AudioManager audio_;
    AudioSettings audio_settings_;

    /** @brief Zmienia głośność wybranej pozycji opcji o delta procent*/
    void change_volume(OptionsOption option, int delta, bool wrap = false);

    /** @brief Przekazuje aktualne ustawienia głośności do silnika audio*/
    void apply_audio_settings();

    /**
     * @brief Przełącza okno aplikacji między trybem okienkowym a pełnoekranowym.
     * @param fullscreen true dla trybu pełnoekranowego, false dla trybu okienkowego.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void set_fullscreen(bool fullscreen);


    /**
     * @brief Przełącza grę w tryb rozgrywki, resetuje scenę oraz blokuje kursor myszy dla kamery TPP.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void start_game();

    /**
     * @brief Obsługuje nawigację w menu głównym za pomocą klawiatury ("Start", "Opcje", "Exit").
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void process_menu_input();

    /**
     * @brief Obsługuje nawigację klawiaturą w menu opcji (przełączanie trybu okno/pełny ekran oraz powrót).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void process_options_input();

    /**
     * @brief Obsługuje wejście z klawiatury, powrót z opcji/gry oraz odblokowanie kursora przy powrocie do menu.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void process_input();

    void on_cursor_pos(double xpos, double ypos);
    void on_mouse_button(int button, int action);
    void on_scroll(double yoffset);

    static void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos);
    static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
    static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
    static void framebuffer_size_callback(GLFWwindow* window, int width, int height);
};

#endif // APP_H
