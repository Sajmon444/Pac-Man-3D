
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "MenuRenderer.h"
#include "MazeScene.h"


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
    BACK = 1
};

GameState current_state = GameState::MENU;
MenuOption selected_option = MenuOption::START;
OptionsOption selected_options_item = OptionsOption::DISPLAY_MODE;

bool key_up_pressed = false;
bool key_down_pressed = false;
bool key_left_pressed = false;
bool key_right_pressed = false;
bool key_enter_pressed = false;
bool key_escape_pressed = false;

bool is_fullscreen = false;
int saved_win_x = 100;
int saved_win_y = 100;
int saved_win_w = 800;
int saved_win_h = 600;

int player_lives = 3;
int player_score = 0;

MazeScene* g_maze_scene = nullptr;

struct UiRect {
    float cx;
    float cy;
    float w;
    float h;
};

/**
 * @brief Przełącza okno aplikacji między trybem okienkowym a pełnoekranowym.
 * @param window     Wskaźnik na okno GLFW.
 * @param fullscreen true dla trybu pełnoekranowego, false dla trybu okienkowego.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void set_fullscreen(GLFWwindow* window, bool fullscreen) {
    if (is_fullscreen == fullscreen) {
        return;
    }

    if (fullscreen) {
        glfwGetWindowPos(window, &saved_win_x, &saved_win_y);
        glfwGetWindowSize(window, &saved_win_w, &saved_win_h);

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = (monitor != nullptr) ? glfwGetVideoMode(monitor) : nullptr;
        if (monitor != nullptr && mode != nullptr) {
            glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
            is_fullscreen = true;
            std::cout << "[OPCJE] Tryb wyswietlania: PELNY EKRAN (" << mode->width << "x" << mode->height << ")\n";
        }
    } else {
        glfwSetWindowMonitor(window, nullptr, saved_win_x, saved_win_y, saved_win_w, saved_win_h, 0);
        is_fullscreen = false;
        std::cout << "[OPCJE] Tryb wyswietlania: OKNO (" << saved_win_w << "x" << saved_win_h << ")\n";
    }
}

/**
 * @brief Sprawdza, czy pozycja kursora trafia w którykolwiek z prostokątnych przycisków UI.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool hit_test_rects(GLFWwindow* window, double xpos, double ypos, const UiRect* rects, int count, int& out_index) {
    int win_w = 0;
    int win_h = 0;
    glfwGetWindowSize(window, &win_w, &win_h);
    if (win_w <= 0 || win_h <= 0) {
        return false;
    }

    const float ndc_x = static_cast<float>(xpos / win_w) * 2.0f - 1.0f;
    const float ndc_y = 1.0f - static_cast<float>(ypos / win_h) * 2.0f;

    for (int i = 0; i < count; ++i) {
        const float half_w = rects[i].w * 0.5f;
        const float half_h = rects[i].h * 0.5f;
        if (ndc_x >= rects[i].cx - half_w && ndc_x <= rects[i].cx + half_w &&
            ndc_y >= rects[i].cy - half_h && ndc_y <= rects[i].cy + half_h) {
            out_index = i;
            return true;
        }
    }
    return false;
}

/**
 * @brief Sprawdza trafienie kursora w przyciski menu głównego ("Start", "Opcje", "Exit").
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool hit_test_menu_button(GLFWwindow* window, double xpos, double ypos, MenuOption& out_option) {
    static constexpr UiRect kMenuRects[3] = {
        { 0.0f,  0.30f, 0.60f, 0.20f },
        { 0.0f,  0.00f, 0.60f, 0.20f },
        { 0.0f, -0.30f, 0.60f, 0.20f }
    };
    int idx = 0;
    if (hit_test_rects(window, xpos, ypos, kMenuRects, 3, idx)) {
        out_option = static_cast<MenuOption>(idx);
        return true;
    }
    return false;
}

/**
 * @brief Sprawdza trafienie kursora w przyciski ekranu opcji ("Tryb", "Powrot").
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool hit_test_options_button(GLFWwindow* window, double xpos, double ypos, OptionsOption& out_option) {
    static constexpr UiRect kOptionsRects[2] = {
        { 0.0f,  0.12f, 0.60f, 0.20f },
        { 0.0f, -0.22f, 0.60f, 0.20f }
    };
    int idx = 0;
    if (hit_test_rects(window, xpos, ypos, kOptionsRects, 2, idx)) {
        out_option = static_cast<OptionsOption>(idx);
        return true;
    }
    return false;
}

/**
 * @brief Przełącza grę w tryb rozgrywki, resetuje scenę oraz blokuje kursor myszy dla kamery TPP.
 * @param window Wskaźnik na aktywne okno GLFW.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void start_game(GLFWwindow* window) {
    current_state = GameState::PLAYING;
    player_lives = 3;
    player_score = 0;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwPollEvents();
    if (g_maze_scene != nullptr) {
        g_maze_scene->reset_scene();
    }
    std::cout << "[STAN] Przejscie do sceny z labiryntem (PLAYING).\n";
}

/**
 * @brief Obsługuje ruch kursora myszy w menu głównym, ekranie opcji oraz scenie 3D.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {
    if (current_state == GameState::MENU) {
        MenuOption hovered = selected_option;
        if (hit_test_menu_button(window, xpos, ypos, hovered)) {
            selected_option = hovered;
        }
    } else if (current_state == GameState::OPTIONS) {
        OptionsOption hovered = selected_options_item;
        if (hit_test_options_button(window, xpos, ypos, hovered)) {
            selected_options_item = hovered;
        }
    } else if (g_maze_scene != nullptr) {
        g_maze_scene->on_cursor_pos(xpos, ypos);
    }
}

/**
 * @brief Obsługuje kliknięcia myszą w menu głównym, ekranie opcji oraz przekazuje zdarzenia przycisków do sceny gry.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    (void)mods;
    if (current_state == GameState::MENU) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            double xpos = 0.0;
            double ypos = 0.0;
            glfwGetCursorPos(window, &xpos, &ypos);
            MenuOption clicked = selected_option;
            if (hit_test_menu_button(window, xpos, ypos, clicked)) {
                selected_option = clicked;
                if (clicked == MenuOption::START) {
                    start_game(window);
                } else if (clicked == MenuOption::OPTIONS) {
                    current_state = GameState::OPTIONS;
                    selected_options_item = OptionsOption::DISPLAY_MODE;
                } else if (clicked == MenuOption::EXIT) {
                    glfwSetWindowShouldClose(window, true);
                }
            }
        }
    } else if (current_state == GameState::OPTIONS) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            double xpos = 0.0;
            double ypos = 0.0;
            glfwGetCursorPos(window, &xpos, &ypos);
            OptionsOption clicked = selected_options_item;
            if (hit_test_options_button(window, xpos, ypos, clicked)) {
                selected_options_item = clicked;
                if (clicked == OptionsOption::DISPLAY_MODE) {
                    set_fullscreen(window, !is_fullscreen);
                } else if (clicked == OptionsOption::BACK) {
                    current_state = GameState::MENU;
                }
            }
        }
    } else if (g_maze_scene != nullptr) {
        g_maze_scene->on_mouse_button(button, action);
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window;
    (void)xoffset;
    if (current_state == GameState::PLAYING && g_maze_scene != nullptr) {
        g_maze_scene->on_scroll(yoffset);
    }
}

/**
 * @brief Dopasowuje obszar renderowania po zmianie rozmiaru okna.
 * @param window Wskaźnik na okno GLFW.
 * @param width  Nowa szerokość w pikselach.
 * @param height Nowa wysokość w pikselach.
 */
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

/**
 * @brief Obsługuje nawigację w menu głównym za pomocą klawiatury ("Start", "Opcje", "Exit").
 * @param window Wskaźnik na aktywne okno GLFW.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void process_menu_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        if (!key_up_pressed) {
            int idx = (static_cast<int>(selected_option) + 2) % 3;
            selected_option = static_cast<MenuOption>(idx);
            key_up_pressed = true;
        }
    } else {
        key_up_pressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        if (!key_down_pressed) {
            int idx = (static_cast<int>(selected_option) + 1) % 3;
            selected_option = static_cast<MenuOption>(idx);
            key_down_pressed = true;
        }
    } else {
        key_down_pressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (!key_enter_pressed) {
            if (selected_option == MenuOption::START) {
                start_game(window);
            } else if (selected_option == MenuOption::OPTIONS) {
                current_state = GameState::OPTIONS;
                selected_options_item = OptionsOption::DISPLAY_MODE;
            } else if (selected_option == MenuOption::EXIT) {
                glfwSetWindowShouldClose(window, true);
            }
            key_enter_pressed = true;
        }
    } else {
        key_enter_pressed = false;
    }
}

/**
 * @brief Obsługuje nawigację klawiaturą w menu opcji (przełączanie trybu okno/pełny ekran oraz powrót).
 * @param window Wskaźnik na aktywne okno GLFW.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void process_options_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        if (!key_up_pressed) {
            selected_options_item = (selected_options_item == OptionsOption::DISPLAY_MODE)
                ? OptionsOption::BACK
                : OptionsOption::DISPLAY_MODE;
            key_up_pressed = true;
        }
    } else {
        key_up_pressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        if (!key_down_pressed) {
            selected_options_item = (selected_options_item == OptionsOption::DISPLAY_MODE)
                ? OptionsOption::BACK
                : OptionsOption::DISPLAY_MODE;
            key_down_pressed = true;
        }
    } else {
        key_down_pressed = false;
    }

    const bool left_down = (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS);
    const bool right_down = (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS);
    if (left_down) {
        if (!key_left_pressed && selected_options_item == OptionsOption::DISPLAY_MODE) {
            set_fullscreen(window, !is_fullscreen);
        }
        key_left_pressed = true;
    } else {
        key_left_pressed = false;
    }
    if (right_down) {
        if (!key_right_pressed && selected_options_item == OptionsOption::DISPLAY_MODE) {
            set_fullscreen(window, !is_fullscreen);
        }
        key_right_pressed = true;
    } else {
        key_right_pressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (!key_enter_pressed) {
            if (selected_options_item == OptionsOption::DISPLAY_MODE) {
                set_fullscreen(window, !is_fullscreen);
            } else {
                current_state = GameState::MENU;
            }
            key_enter_pressed = true;
        }
    } else {
        key_enter_pressed = false;
    }
}

/**
 * @brief Obsługuje wejście z klawiatury, powrót z opcji/gry oraz odblokowanie kursora przy powrocie do menu.
 * @param window Wskaźnik na aktywne okno GLFW.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void process_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if (!key_escape_pressed) {
            if (current_state == GameState::PLAYING) {
                current_state = GameState::MENU;
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                std::cout << "[STAN] Powrot do menu (MENU).\n";
            } else if (current_state == GameState::OPTIONS) {
                current_state = GameState::MENU;
            } else {
                glfwSetWindowShouldClose(window, true);
            }
            key_escape_pressed = true;
        }
    } else {
        key_escape_pressed = false;
    }

    if (current_state == GameState::MENU) {
        process_menu_input(window);
    } else if (current_state == GameState::OPTIONS) {
        process_options_input(window);
    }
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Błąd inicjalizacji GLFW.\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "Pac-Man 3D", nullptr, nullptr);
    if (!window) {
        std::cerr << "Nie udało się utworzyć okna GLFW.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Błąd inicjalizacji GLAD.\n";
        glfwTerminate();
        return -1;
    }

    std::cout << "[MENU] Wybrano: START (kliknij myszka albo uzyj W/S / strzalek oraz Enter)\n";

    //MenuRenderer menu_renderer("assets/fonts/GasoekOne-Regular.ttf");
    MenuRenderer menu_renderer("assets/fonts/RubikVinyl-Regular.ttf");
    MazeScene maze_scene("assets/models");
    g_maze_scene = &maze_scene;

    double last_time = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float delta_time = static_cast<float>(now - last_time);
        last_time = now;

        process_input(window);

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);

        if (current_state == GameState::MENU) {
            // Tło dla menu
            glClearColor(0.08f, 0.10f, 0.18f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            if (width > 0 && height > 0) {
                menu_renderer.render(static_cast<int>(selected_option), width, height);
            }
        } else if (current_state == GameState::OPTIONS) {
            glClearColor(0.08f, 0.10f, 0.18f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            if (width > 0 && height > 0) {
                menu_renderer.render_options(static_cast<int>(selected_options_item), is_fullscreen, width, height);
            }
        } else {
            maze_scene.update(delta_time, window);
            glClearColor(0.02f, 0.03f, 0.07f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            maze_scene.render(width, height);
            menu_renderer.render_hud(player_lives, player_score, width, height);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    g_maze_scene = nullptr;

    glfwTerminate();
    return 0;
}