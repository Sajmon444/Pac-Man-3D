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

void MenuRenderer::render(int selected_index, int window_width, int window_height) const {
    // 1. Rysowanie prostokątnych przycisków
    shader_->use();
    glBindVertexArray(vao_);

    bool start_active = (selected_index == 0);
    bool exit_active = (selected_index == 1);

    draw_button(0.0f, 0.2f, 0.6f, 0.22f, start_active);
    draw_button(0.0f, -0.2f, 0.6f, 0.22f, exit_active);

    glBindVertexArray(0);

    // 2. Rysowanie napisów na przyciskach (ciemny tekst na żółtym tle, jasny na niebieskim)
    if (start_active) {
        text_renderer_->render_text_centered("Start", 0.0f, 0.2f, window_width, window_height, 0.08f, 0.10f, 0.18f);
    } else {
        text_renderer_->render_text_centered("Start", 0.0f, 0.2f, window_width, window_height, 0.95f, 0.95f, 0.98f);
    }

    if (exit_active) {
        text_renderer_->render_text_centered("Exit", 0.0f, -0.2f, window_width, window_height, 0.08f, 0.10f, 0.18f);
    } else {
        text_renderer_->render_text_centered("Exit", 0.0f, -0.2f, window_width, window_height, 0.95f, 0.95f, 0.98f);
    }
}

void MenuRenderer::draw_button(float offset_x, float offset_y, float width, float height, bool is_active) const {
    shader_->set_vec2("uOffset", offset_x, offset_y);
    shader_->set_vec2("uScale", width, height);

    if (is_active) {
        shader_->set_vec3("uColor", 1.0f, 1.0f, 0.0f);
    } else {
        shader_->set_vec3("uColor", 33.0f / 255.0f, 33.0f / 255.0f, 222.0f / 255.0f);
    }

    glDrawArrays(GL_TRIANGLES, 0, 6);
}