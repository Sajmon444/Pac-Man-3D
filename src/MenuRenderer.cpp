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

MenuRenderer::MenuRenderer() : vao_(0), vbo_(0), shader_(nullptr) {
    shader_ = new Shader(kVertexShaderSrc, kFragmentShaderSrc);

    // Jednostkowy kwadrat wyśrodkowany w (0,0) o wymiarach 1x1 (od -0.5 do 0.5)
    float vertices[] = {
        -0.5f,  0.5f, // Lewy górny
        -0.5f, -0.5f, // Lewy dolny
         0.5f, -0.5f, // Prawy dolny

        -0.5f,  0.5f, // Lewy górny
         0.5f, -0.5f, // Prawy dolny
         0.5f,  0.5f  // Prawy górny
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
    delete shader_;
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
}

void MenuRenderer::render(int selected_index) const {
    shader_->use();
    glBindVertexArray(vao_);

    // Przycisk 1: START (górny)
    draw_button(0.0f, 0.2f, 0.6f, 0.22f, selected_index == 0);

    // Przycisk 2: EXIT (dolny)
    draw_button(0.0f, -0.2f, 0.6f, 0.22f, selected_index == 1);

    glBindVertexArray(0);
}

void MenuRenderer::draw_button(float offset_x, float offset_y, float width, float height, bool is_active) const {
    shader_->set_vec2("uOffset", offset_x, offset_y);
    shader_->set_vec2("uScale", width, height);

    if (is_active) {
        // Żółty kolor dla aktywnej opcji
        shader_->set_vec3("uColor", 1.0f, 0.85f, 0.1f);
    } else {
        // Stonowany niebieski dla nieaktywnej opcji
        shader_->set_vec3("uColor", 0.18f, 0.28f, 0.48f);
    }

    glDrawArrays(GL_TRIANGLES, 0, 6);
}