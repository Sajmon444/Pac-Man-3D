
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "MenuRenderer.h"
#include "MazeScene.h"


enum class GameState {
    MENU,
    PLAYING
};


enum class MenuOption {
    START = 0,
    EXIT = 1
};

GameState current_state = GameState::MENU;
MenuOption selected_option = MenuOption::START;

bool key_up_pressed = false;
bool key_down_pressed = false;
bool key_enter_pressed = false;
bool key_escape_pressed = false;

MazeScene* g_maze_scene = nullptr;

bool hit_test_menu_button(GLFWwindow* window, double xpos, double ypos, MenuOption& out_option) {
    int win_w = 0;
    int win_h = 0;
    glfwGetWindowSize(window, &win_w, &win_h);
    if (win_w <= 0 || win_h <= 0) {
        return false;
    }

    float ndc_x = static_cast<float>(xpos / win_w) * 2.0f - 1.0f;
    float ndc_y = 1.0f - static_cast<float>(ypos / win_h) * 2.0f;

    if (ndc_x >= -0.3f && ndc_x <= 0.3f) {
        if (ndc_y >= 0.09f && ndc_y <= 0.31f) {
            out_option = MenuOption::START;
            return true;
        }
        if (ndc_y >= -0.31f && ndc_y <= -0.09f) {
            out_option = MenuOption::EXIT;
            return true;
        }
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
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwPollEvents();
    if (g_maze_scene != nullptr) {
        g_maze_scene->reset_scene();
    }
    std::cout << "[STAN] Przejscie do sceny z labiryntem (PLAYING).\n";
}

void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {
    if (current_state == GameState::MENU) {
        MenuOption hovered = selected_option;
        if (hit_test_menu_button(window, xpos, ypos, hovered)) {
            selected_option = hovered;
        }
    } else if (g_maze_scene != nullptr) {
        g_maze_scene->on_cursor_pos(xpos, ypos);
    }
}

/**
 * @brief Obsługuje kliknięcia myszą w menu głównym oraz przekazuje zdarzenia przycisków do sceny gry.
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
                } else if (clicked == MenuOption::EXIT) {
                    glfwSetWindowShouldClose(window, true);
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
 * @brief Obsługuje nawigację w menu głównym za pomocą klawiatury.
 * @param window Wskaźnik na aktywne okno GLFW.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void process_menu_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        if (!key_up_pressed) {
            selected_option = MenuOption::START;
            std::cout << "[MENU] Wybrano: START\n";
            key_up_pressed = true;
        }
    } else {
        key_up_pressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        if (!key_down_pressed) {
            selected_option = MenuOption::EXIT;
            std::cout << "[MENU] Wybrano: EXIT\n";
            key_down_pressed = true;
        }
    } else {
        key_down_pressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
        if (!key_enter_pressed) {
            if (selected_option == MenuOption::START) {
                start_game(window);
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
 * @brief Obsługuje wejście z klawiatury oraz odblokowanie kursora przy powrocie do menu.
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
        } else {
            maze_scene.update(delta_time, window);
            glClearColor(0.02f, 0.03f, 0.07f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            maze_scene.render(width, height);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    g_maze_scene = nullptr;

    glfwTerminate();
    return 0;
}