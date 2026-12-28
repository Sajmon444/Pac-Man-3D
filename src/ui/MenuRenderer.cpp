/**
- @file MenuRenderer.cpp
- @brief Implementacja klasy MenuRenderer odpowiedzialnej za grafikę menu 2D.
- @date 2026-11-23
- @author Szymon Pawełczyk (39101)
 */

#include "MenuRenderer.h"
#include <glad/glad.h>

namespace {
    const char* kVertexShaderSrc = R"(
        #version 330 core
        layout (location = 0) in vec2 aPos;

        uniform vec2 uOffset;
        uniform vec2 uScale;

        void main() {
            vec2 pos = aPos * uScale + uOffset;
            gl_Position = vec4(pos, 0.0, 1.0);
        }
    )";

    const char* kFragmentShaderSrc = R"(
        #version 330 core
        out vec4 FragColor;

        uniform vec3 uColor;

        void main() {
            FragColor = vec4(uColor, 1.0);
        }
    )";
}

MenuRenderer::MenuRenderer(const std::string& font_path)
    : vao_(0), vbo_(0), shader_(nullptr), text_renderer_(nullptr) {
    shader_ = new Shader(kVertexShaderSrc, kFragmentShaderSrc);
    text_renderer_ = new TextRenderer(font_path, 36.0f);

    // Jednostkowy kwadrat wyśrodkowany w (0,0) o wymiarach 1x1
    float vertices[] = {
        -0.5f,  0.5f,
        -0.5f, -0.5f,
         0.5f, -0.5f,

        -0.5f,  0.5f,
         0.5f, -0.5f,
         0.5f,  0.5f
    };

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

MenuRenderer::~MenuRenderer() {
    delete text_renderer_;
    delete shader_;
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
}

/**
 * @brief Renderuje przyciski menu głównego ("Start", "Opcje", "Exit").
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MenuRenderer::render(int selected_index, int window_width, int window_height) const {
    const ButtonItem buttons[3] = {
        { 0.0f,  0.30f, 0.6f, 0.20f, "Start" },
        { 0.0f,  0.00f, 0.6f, 0.20f, "Opcje" },
        { 0.0f, -0.30f, 0.6f, 0.20f, "Exit"  }
    };
    render_buttons(buttons, 3, selected_index, window_width, window_height);
}

/**
 * @brief Renderuje ekran opcji z przełącznikiem trybu okienkowego/pełnoekranowego oraz przyciskiem powrotu.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MenuRenderer::render_options(int selected_index, bool is_fullscreen, int master_percent, int sfx_percent, int music_percent, int window_width, int window_height) const {
    text_renderer_->render_text_centered("Opcje", 0.0f, 0.58f, window_width, window_height, 1.0f, 1.0f, 0.0f);

    const char* mode_label = is_fullscreen ? "Pelny ekran" : "Tryb: Okno";
    const std::string master_label = "Glosnosc: " + std::to_string(master_percent) + "%";
    const std::string sfx_label = "Efekty: " + std::to_string(sfx_percent) + "%";
    const std::string music_label = "Muzyka: " + std::to_string(music_percent) + "%";
    const ButtonItem buttons[5] = {
        { 0.0f,  0.32f, 0.70f, 0.15f, mode_label },
        { 0.0f,  0.14f, 0.70f, 0.15f, master_label.c_str() },
        { 0.0f, -0.04f, 0.70f, 0.15f, sfx_label.c_str() },
        { 0.0f, -0.22f, 0.70f, 0.15f, music_label.c_str() },
        { 0.0f, -0.40f, 0.70f, 0.15f, "Powrot" }
    };
    render_buttons(buttons, 5, selected_index, window_width, window_height);
}

/**
 * @brief Rysuje przyciski z tablicy ButtonItem oraz wyśrodkowane etykiety tekstowe.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MenuRenderer::render_buttons(const ButtonItem* buttons, int count, int selected_index, int window_width, int window_height) const {
    shader_->use();
    glBindVertexArray(vao_);

    for (int i = 0; i < count; ++i) {
        draw_button(buttons[i].x, buttons[i].y, buttons[i].w, buttons[i].h, selected_index == i);
    }

    glBindVertexArray(0);

    for (int i = 0; i < count; ++i) {
        const bool active = (selected_index == i);
        const float r = active ? 0.08f : 0.95f;
        const float g = active ? 0.10f : 0.95f;
        const float b = active ? 0.18f : 0.98f;
        text_renderer_->render_text_centered(buttons[i].label, buttons[i].x, buttons[i].y, window_width, window_height, r, g, b);
    }
}

void MenuRenderer::draw_button(float offset_x, float offset_y, float width, float height, bool is_active) const {
    if (is_active) {
        draw_rect(offset_x, offset_y, width, height, 1.0f, 1.0f, 0.0f);
    } else {
        draw_rect(offset_x, offset_y, width, height, 33.0f / 255.0f, 33.0f / 255.0f, 222.0f / 255.0f);
    }
}

/**
 * @brief Rysuje pojedynczy prostokąt w przestrzeni NDC o zadanym kolorze RGB.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MenuRenderer::draw_rect(float offset_x, float offset_y, float width, float height, float r, float g, float b) const {
    shader_->set_vec2("uOffset", offset_x, offset_y);
    shader_->set_vec2("uScale", width, height);
    shader_->set_vec3("uColor", r, g, b);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

/**
 * @brief Rysuje pikselowe serce życia (siatka 7x6) z korekcją proporcji okna.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MenuRenderer::draw_heart(float center_x, float center_y, float height_ndc, float aspect, bool filled) const {
    static constexpr const char* kHeartRows[6] = {
        ".XX.XX.",
        "XXXXXXX",
        "XXXXXXX",
        ".XXXXX.",
        "..XXX..",
        "...X..."
    };
    const float cell_h = height_ndc / 6.0f;
    const float cell_w = cell_h / aspect;
    const float r = filled ? 0.96f : 0.22f;
    const float g = filled ? 0.16f : 0.24f;
    const float b = filled ? 0.24f : 0.34f;

    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            if (kHeartRows[row][col] != 'X') {
                continue;
            }
            const float px = center_x + (static_cast<float>(col) - 3.0f) * cell_w;
            const float py = center_y + (2.5f - static_cast<float>(row)) * cell_h;
            draw_rect(px, py, cell_w * 0.96f, cell_h * 0.96f, r, g, b);
        }
    }
}

/**
 * @brief Renderuje panel HUD w lewym górnym rogu (3 serca życia oraz licznik punktów).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MenuRenderer::render_hud(int lives, int score, int window_width, int window_height) const {
    if (window_width <= 0 || window_height <= 0) {
        return;
    }

    const float aspect = static_cast<float>(window_width) / static_cast<float>(window_height);

    shader_->use();
    glBindVertexArray(vao_);

    // Tło panelu HUD z niebieską ramką w lewym górnym rogu
    draw_rect(-0.74f, 0.84f, 0.44f, 0.25f, 33.0f / 255.0f, 33.0f / 255.0f, 222.0f / 255.0f);
    draw_rect(-0.74f, 0.84f, 0.425f, 0.23f, 0.04f, 0.06f, 0.14f);

    // 3 serca w górnym rzędzie panelu
    for (int i = 0; i < 3; ++i) {
        const float heart_x = -0.84f + static_cast<float>(i) * 0.10f;
        draw_heart(heart_x, 0.89f, 0.075f, aspect, i < lives);
    }

    glBindVertexArray(0);

    // Licznik punktów poniżej serc (przeskalowany, aby zawsze mieścił się w ramce)
    const std::string score_text = "Punkty: " + std::to_string(score);
    text_renderer_->render_text_centered(score_text, -0.74f, 0.78f, window_width, window_height, 1.0f, 1.0f, 0.0f, 0.65f);
}