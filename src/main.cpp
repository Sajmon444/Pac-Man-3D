/**
 * @file main.cpp
 * @brief Inicjalizacja okna, maszyna stanów gry oraz obsługa logiki menu głównego (OpenGL 3.3 Core).
 * @date 2026-11-23
 * @author Szymon Pawełczyk (39101)
 */

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "MenuRenderer.h"

/**
 * @enum GameState
 * @brief Określa aktualny stan działania aplikacji.
 */
enum class GameState {
    MENU,    ///< Ekran menu głównego z wyborem opcji Start / Exit.
    PLAYING  ///< Właściwa rozgrywka Pac-Man 3D.
};

/**
 * @enum MenuOption
 * @brief Dostępne opcje w menu głównym.
 */
enum class MenuOption {
    START = 0, ///< Rozpoczęcie nowej gry.
    EXIT = 1   ///< Zamknięcie aplikacji.
};

// Zmienne stanu aplikacji
GameState current_state = GameState::MENU;
MenuOption selected_option = MenuOption::START;

// Flagi zapobiegające wielokrotnemu przełączaniu przy przytrzymaniu klawisza
bool key_up_pressed = false;
bool key_down_pressed = false;
bool key_enter_pressed = false;
bool key_escape_pressed = false;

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
                current_state = GameState::PLAYING;
                std::cout << "[STAN] Przejscie do gry (PLAYING).\n";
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
 * @brief Obsługuje wejście z klawiatury w zależności od aktualnego stanu gry.
 * @param window Wskaźnik na aktywne okno GLFW.
 */
void process_input(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if (!key_escape_pressed) {
            if (current_state == GameState::PLAYING) {
                current_state = GameState::MENU;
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

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Błąd inicjalizacji GLAD.\n";
        glfwTerminate();
        return -1;
    }

    std::cout << "[MENU] Wybrano: START (uzyj strzalek W/S lub Gora/Dol oraz Enter)\n";

    //MenuRenderer menu_renderer("assets/fonts/GasoekOne-Regular.ttf");
    MenuRenderer menu_renderer("assets/fonts/RubikVinyl-Regular.ttf");
    while (!glfwWindowShouldClose(window)) {
        process_input(window);

        int width = 0;
        int height = 0;
        glfwGetWindowSize(window, &width, &height);

        if (current_state == GameState::MENU) {
            // Tło dla menu
            glClearColor(0.08f, 0.10f, 0.18f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            if (width > 0 && height > 0) {
                menu_renderer.render(static_cast<int>(selected_option), width, height);
            }
        } else {
            // Tło dla gry
            glClearColor(0.1f, 0.2f, 0.25f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}