/**
 * @file App.cpp
 * @brief Implementacja klasy App zarządzającej oknem, stanem gry i pętlą główną.
 */

#include "app/App.h"
#include "ui/MenuRenderer.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

namespace {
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
        static constexpr UiRect kOptionsRects[kOptionsItemCount] = {
            { 0.0f,  0.32f, 0.70f, 0.15f },
            { 0.0f,  0.14f, 0.70f, 0.15f },
            { 0.0f, -0.04f, 0.70f, 0.15f },
            { 0.0f, -0.22f, 0.70f, 0.15f },
            { 0.0f, -0.40f, 0.70f, 0.15f }
        };
        int idx = 0;
        if (hit_test_rects(window, xpos, ypos, kOptionsRects, kOptionsItemCount, idx)) {
            out_option = static_cast<OptionsOption>(idx);
            return true;
        }
        return false;
    }
}

App::App()
    : window_(nullptr),
      current_state_(GameState::MENU),
      selected_option_(MenuOption::START),
      selected_options_item_(OptionsOption::DISPLAY_MODE),
      key_up_pressed_(false),
      key_down_pressed_(false),
      key_left_pressed_(false),
      key_right_pressed_(false),
      key_enter_pressed_(false),
      key_escape_pressed_(false),
      is_fullscreen_(false),
      saved_win_x_(100),
      saved_win_y_(100),
      saved_win_w_(800),
      saved_win_h_(600),
      player_lives_(3),
      player_score_(0),
      maze_scene_(nullptr) {
}

App::~App() = default;

void App::set_fullscreen(bool fullscreen) {
    if (is_fullscreen_ == fullscreen) {
        return;
    }

    if (fullscreen) {
        glfwGetWindowPos(window_, &saved_win_x_, &saved_win_y_);
        glfwGetWindowSize(window_, &saved_win_w_, &saved_win_h_);

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = (monitor != nullptr) ? glfwGetVideoMode(monitor) : nullptr;
        if (monitor != nullptr && mode != nullptr) {
            glfwSetWindowMonitor(window_, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
            is_fullscreen_ = true;
            std::cout << "[OPCJE] Tryb wyswietlania: PELNY EKRAN (" << mode->width << "x" << mode->height << ")\n";
        }
    } else {
        glfwSetWindowMonitor(window_, nullptr, saved_win_x_, saved_win_y_, saved_win_w_, saved_win_h_, 0);
        is_fullscreen_ = false;
        std::cout << "[OPCJE] Tryb wyswietlania: OKNO (" << saved_win_w_ << "x" << saved_win_h_ << ")\n";
    }
}

void App::apply_audio_settings() {
    audio_.set_master_volume(static_cast<float>(audio_settings_.master_percent) / 100.0f);
    audio_.set_music_volume(static_cast<float>(audio_settings_.music_percent) / 100.0f);
    audio_.set_sfx_volume(static_cast<float>(audio_settings_.sfx_percent) / 100.0f);
}

void App::change_volume(OptionsOption option, int delta, bool wrap) {
    int* value = nullptr;
    if (option == OptionsOption::MASTER_VOLUME) {
        value = &audio_settings_.master_percent;
    } else if (option == OptionsOption::SFX_VOLUME) {
        value = &audio_settings_.sfx_percent;
    } else if (option == OptionsOption::MUSIC_VOLUME) {
        value = &audio_settings_.music_percent;
    } else {
        return;
    }

    *value += delta;
    if (*value > 100) {
        *value = wrap ? 0 : 100;
    }
    if (*value < 0) {
        *value = 0;
    }

    apply_audio_settings();
}

void App::start_game() {
    current_state_ = GameState::PLAYING;
    player_lives_ = 3;
    player_score_ = 0;
    audio_.play_intro();
    glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwPollEvents();
    if (maze_scene_ != nullptr) {
        maze_scene_->reset_scene();
    }
    std::cout << "[STAN] Przejscie do sceny z labiryntem (PLAYING).\n";
}

void App::on_cursor_pos(double xpos, double ypos) {
    if (current_state_ == GameState::MENU) {
        MenuOption hovered = selected_option_;
        if (hit_test_menu_button(window_, xpos, ypos, hovered)) {
            selected_option_ = hovered;
        }
    } else if (current_state_ == GameState::OPTIONS) {
        OptionsOption hovered = selected_options_item_;
        if (hit_test_options_button(window_, xpos, ypos, hovered)) {
            selected_options_item_ = hovered;
        }
    } else if (maze_scene_ != nullptr) {
        maze_scene_->on_cursor_pos(xpos, ypos);
    }
}

void App::on_mouse_button(int button, int action) {
    if (current_state_ == GameState::MENU) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            double xpos = 0.0;
            double ypos = 0.0;
            glfwGetCursorPos(window_, &xpos, &ypos);
            MenuOption clicked = selected_option_;
            if (hit_test_menu_button(window_, xpos, ypos, clicked)) {
                selected_option_ = clicked;
                if (clicked == MenuOption::START) {
                    start_game();
                } else if (clicked == MenuOption::OPTIONS) {
                    current_state_ = GameState::OPTIONS;
                    selected_options_item_ = OptionsOption::DISPLAY_MODE;
                } else if (clicked == MenuOption::EXIT) {
                    glfwSetWindowShouldClose(window_, true);
                }
            }
        }
    } else if (current_state_ == GameState::OPTIONS) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            double xpos = 0.0;
            double ypos = 0.0;
            glfwGetCursorPos(window_, &xpos, &ypos);
            OptionsOption clicked = selected_options_item_;
            if (hit_test_options_button(window_, xpos, ypos, clicked)) {
                selected_options_item_ = clicked;
                if (clicked == OptionsOption::DISPLAY_MODE) {
                    set_fullscreen(!is_fullscreen_);
                } else if (clicked == OptionsOption::BACK) {
                    current_state_ = GameState::MENU;
                } else {
                    change_volume(clicked, 10, true);
                }
            }
        }
    } else if (maze_scene_ != nullptr) {
        maze_scene_->on_mouse_button(button, action);
    }
}

void App::on_scroll(double yoffset) {
    if (current_state_ == GameState::PLAYING && maze_scene_ != nullptr) {
        maze_scene_->on_scroll(yoffset);
    }
}

void App::cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->on_cursor_pos(xpos, ypos);
    }
}

void App::mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    (void)mods;
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->on_mouse_button(button, action);
    }
}

void App::scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)xoffset;
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->on_scroll(yoffset);
    }
}

void App::framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    (void)window;
    glViewport(0, 0, width, height);
}

void App::process_menu_input() {
    if (glfwGetKey(window_, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_W) == GLFW_PRESS) {
        if (!key_up_pressed_) {
            int idx = (static_cast<int>(selected_option_) + 2) % 3;
            selected_option_ = static_cast<MenuOption>(idx);
            key_up_pressed_ = true;
        }
    } else {
        key_up_pressed_ = false;
    }

    if (glfwGetKey(window_, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS) {
        if (!key_down_pressed_) {
            int idx = (static_cast<int>(selected_option_) + 1) % 3;
            selected_option_ = static_cast<MenuOption>(idx);
            key_down_pressed_ = true;
        }
    } else {
        key_down_pressed_ = false;
    }

    if (glfwGetKey(window_, GLFW_KEY_ENTER) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (!key_enter_pressed_) {
            if (selected_option_ == MenuOption::START) {
                start_game();
            } else if (selected_option_ == MenuOption::OPTIONS) {
                current_state_ = GameState::OPTIONS;
                selected_options_item_ = OptionsOption::DISPLAY_MODE;
            } else if (selected_option_ == MenuOption::EXIT) {
                glfwSetWindowShouldClose(window_, true);
            }
            key_enter_pressed_ = true;
        }
    } else {
        key_enter_pressed_ = false;
    }
}

void App::process_options_input() {
    if (glfwGetKey(window_, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_W) == GLFW_PRESS) {
        if (!key_up_pressed_) {
            const int idx = (static_cast<int>(selected_options_item_) + kOptionsItemCount - 1) % kOptionsItemCount;
            selected_options_item_ = static_cast<OptionsOption>(idx);
            key_up_pressed_ = true;
        }
    } else {
        key_up_pressed_ = false;
    }

    if (glfwGetKey(window_, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS) {
        if (!key_down_pressed_) {
            const int idx = (static_cast<int>(selected_options_item_) + kOptionsItemCount + 1) % kOptionsItemCount;
            selected_options_item_ = static_cast<OptionsOption>(idx);
            key_down_pressed_ = true;
        }
    } else {
        key_down_pressed_ = false;
    }

    const bool left_down = (glfwGetKey(window_, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_A) == GLFW_PRESS);
    const bool right_down = (glfwGetKey(window_, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_D) == GLFW_PRESS);
    if (left_down) {
        if (!key_left_pressed_) {
            if (selected_options_item_ == OptionsOption::DISPLAY_MODE) {
                set_fullscreen(!is_fullscreen_);
            } else {
                change_volume(selected_options_item_, -10);
            }
        }
        key_left_pressed_ = true;
    } else {
        key_left_pressed_ = false;
    }
    if (right_down) {
        if (!key_right_pressed_) {
            if (selected_options_item_ == OptionsOption::DISPLAY_MODE) {
                set_fullscreen(!is_fullscreen_);
            } else {
                change_volume(selected_options_item_, 10);
            }
        }
        key_right_pressed_ = true;
    } else {
        key_right_pressed_ = false;
    }

    if (glfwGetKey(window_, GLFW_KEY_ENTER) == GLFW_PRESS || glfwGetKey(window_, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (!key_enter_pressed_) {
            if (selected_options_item_ == OptionsOption::DISPLAY_MODE) {
                set_fullscreen(!is_fullscreen_);
            } else if (selected_options_item_ == OptionsOption::BACK) {
                current_state_ = GameState::MENU;
            } else {
                change_volume(selected_options_item_, 10, true);
            }
            key_enter_pressed_ = true;
        }
    } else {
        key_enter_pressed_ = false;
    }
}

void App::process_input() {
    if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if (!key_escape_pressed_) {
            if (current_state_ == GameState::PLAYING) {
                current_state_ = GameState::MENU;
                audio_.stop_intro();
                audio_.set_walk_loop(false);
                glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                std::cout << "[STAN] Powrot do menu (MENU).\n";
            } else if (current_state_ == GameState::OPTIONS) {
                current_state_ = GameState::MENU;
            } else {
                glfwSetWindowShouldClose(window_, true);
            }
            key_escape_pressed_ = true;
        }
    } else {
        key_escape_pressed_ = false;
    }

    if (current_state_ == GameState::MENU) {
        process_menu_input();
    } else if (current_state_ == GameState::OPTIONS) {
        process_options_input();
    }
}

int App::run() {
    if (!glfwInit()) {
        std::cerr << "Błąd inicjalizacji GLFW.\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window_ = glfwCreateWindow(800, 600, "Pac-Man 3D", nullptr, nullptr);
    if (!window_) {
        std::cerr << "Nie udało się utworzyć okna GLFW.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window_);
    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebuffer_size_callback);
    glfwSetCursorPosCallback(window_, cursor_pos_callback);
    glfwSetMouseButtonCallback(window_, mouse_button_callback);
    glfwSetScrollCallback(window_, scroll_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Błąd inicjalizacji GLAD.\n";
        glfwTerminate();
        return -1;
    }
    audio_.init("assets/audio/");
    apply_audio_settings();
    std::cout << "[MENU] Wybrano: START (kliknij myszka albo uzyj W/S / strzalek oraz Enter)\n";

    //MenuRenderer menu_renderer("assets/fonts/GasoekOne-Regular.ttf");
    MenuRenderer menu_renderer("assets/fonts/RubikVinyl-Regular.ttf");
    MazeScene maze_scene("assets/models");
    maze_scene_ = &maze_scene;

    double last_time = glfwGetTime();
    while (!glfwWindowShouldClose(window_)) {
        double now = glfwGetTime();
        float delta_time = static_cast<float>(now - last_time);
        last_time = now;

        process_input();

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window_, &width, &height);

        if (current_state_ == GameState::MENU) {
            // Tło dla menu
            glClearColor(0.08f, 0.10f, 0.18f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            if (width > 0 && height > 0) {
                menu_renderer.render(static_cast<int>(selected_option_), width, height);
            }
        } else if (current_state_ == GameState::OPTIONS) {
            glClearColor(0.08f, 0.10f, 0.18f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            if (width > 0 && height > 0) {
                menu_renderer.render_options(static_cast<int>(selected_options_item_), is_fullscreen_,audio_settings_.master_percent, audio_settings_.sfx_percent, audio_settings_.music_percent,width, height);
            }
        } else {
            maze_scene.update(delta_time, window_);
            audio_.set_walk_loop(maze_scene.pacman_is_moving());
            glClearColor(0.02f, 0.03f, 0.07f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            maze_scene.render(width, height);
            menu_renderer.render_hud(player_lives_, player_score_, width, height);
        }

        glfwSwapBuffers(window_);
        glfwPollEvents();
    }

    maze_scene_ = nullptr;
    glfwTerminate();
    window_ = nullptr;
    return 0;
}
