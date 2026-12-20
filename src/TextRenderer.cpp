/**
 * @file TextRenderer.cpp
 * @brief Implementacja klasy TextRenderer wykorzystującej bibliotekę stb_truetype.
 * @date 2026-11-23
 * @author Szymon Pawełczyk (39101)
 */

#define STB_TRUETYPE_IMPLEMENTATION
#include "TextRenderer.h"
#include <glad/glad.h>
#include <fstream>
#include <iostream>
#include <vector>

namespace {
    const char* kTextVertexShaderSrc = R"(
        #version 330 core
        layout (location = 0) in vec4 aVertex; // xy = pozycja NDC, zw = współrzędne UV tekstury

        out vec2 TexCoords;

        void main() {
            gl_Position = vec4(aVertex.xy, 0.0, 1.0);
            TexCoords = aVertex.zw;
        }
    )";

    const char* kTextFragmentShaderSrc = R"(
        #version 330 core
        in vec2 TexCoords;
        out vec4 FragColor;

        uniform sampler2D uTextAtlas;
        uniform vec3 uTextColor;

        void main() {
            float alpha = texture(uTextAtlas, TexCoords).r;
            FragColor = vec4(uTextColor, alpha);
        }
    )";
}

TextRenderer::TextRenderer(const std::string& font_path, float font_size)
    : texture_id_(0), vao_(0), vbo_(0), shader_(nullptr) {
    shader_ = new Shader(kTextVertexShaderSrc, kTextFragmentShaderSrc);

    // Wczytanie pliku czcionki do pamięci
    std::ifstream file(font_path, std::ios::binary | std::ios::ate);
    if (!file) {
        std::cerr << "Nie udało się otworzyć pliku czcionki: " << font_path << "\n";
        return;
    }

    constexpr int kAtlasSize = 512;

    std::streamsize size = file.tellg();
    if (size <= 0) {
        std::cerr << "Nieprawidłowy rozmiar pliku czcionki: " << font_path << "\n";
        return;
    }
    file.seekg(0, std::ios::beg);
    std::vector<unsigned char> ttf_buffer(size);
    if (!file.read(reinterpret_cast<char*>(ttf_buffer.data()), size)) {
        std::cerr << "Błąd odczytu pliku czcionki: " << font_path << "\n";
        return;
    }

    // Wypalenie znaków ASCII do bitmapy 512x512 w pamięci RAM
    const int atlas_w = kAtlasSize;
    const int atlas_h = kAtlasSize;
    std::vector<unsigned char> bitmap(atlas_w * atlas_h);
    int bake_result = stbtt_BakeFontBitmap(ttf_buffer.data(), 0, font_size, bitmap.data(), atlas_w, atlas_h, 32, 96, char_data_);
    if (bake_result <= 0) {
        std::cerr << "Nie udało się wypalić atlasu czcionki: " << font_path << "\n";
        return;
    }

    // Przesłanie atlasu do tekstury OpenGL
    glGenTextures(1, &texture_id_);
    glBindTexture(GL_TEXTURE_2D, texture_id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, atlas_w, atlas_h, 0, GL_RED, GL_UNSIGNED_BYTE, bitmap.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Przygotowanie dynamicznego VAO/VBO (6 wierzchołków po 4 floaty na znak)
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

TextRenderer::~TextRenderer() {
    delete shader_;
    glDeleteTextures(1, &texture_id_);
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
}

/**
 * @brief Renderuje tekst wyśrodkowany w NDC z obsługą skalowania rozmiaru czcionki.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void TextRenderer::render_text_centered(const std::string& text, float center_x, float center_y, int window_width, int window_height, float r, float g, float b, float scale) const {

    if (texture_id_ == 0 || text.empty()) {
        return;
    }

    // 1. Obliczenie całkowitej szerokości napisu w pikselach ekranu, aby go wyśrodkować
    float temp_x = 0.0f;
    float temp_y = 0.0f;
    for (char c : text) {
        if (c >= 32 && c < 128) {
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(char_data_, 512, 512, c - 32, &temp_x, &temp_y, &q, 1);
        }
    }
    float text_width_px = temp_x * scale;

    // 2. Przeliczenie środka z NDC (-1..1) na piksele ekranu
    float start_x_px = (center_x + 1.0f) * 0.5f * window_width - (text_width_px * 0.5f);
    float start_y_px = (1.0f - center_y) * 0.5f * window_height + 10.0f * scale;

    // Włączenie mieszania kolorów (przezroczystość wokół liter)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader_->use();
    shader_->set_vec3("uTextColor", r, g, b);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_id_);
    glBindVertexArray(vao_);

    // 3. Renderowanie każdego znaku po kolei
    float pen_x = 0.0f;
    float pen_y = 0.0f;
    for (char c : text) {
        if (c < 32 || c >= 128) {
            continue;
        }

        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(char_data_, 512, 512, c - 32, &pen_x, &pen_y, &q, 1);

        const float qx0 = start_x_px + q.x0 * scale;
        const float qy0 = start_y_px + q.y0 * scale;
        const float qx1 = start_x_px + q.x1 * scale;
        const float qy1 = start_y_px + q.y1 * scale;

        // Konwersja współrzędnych pikseli z powrotem na układ NDC OpenGL
        float x0 = (qx0 / window_width) * 2.0f - 1.0f;
        float y0 = 1.0f - (qy0 / window_height) * 2.0f;
        float x1 = (qx1 / window_width) * 2.0f - 1.0f;
        float y1 = 1.0f - (qy1 / window_height) * 2.0f;

        float vertices[6][4] = {
            { x0, y0, q.s0, q.t0 },
            { x0, y1, q.s0, q.t1 },
            { x1, y1, q.s1, q.t1 },

            { x0, y0, q.s0, q.t0 },
            { x1, y1, q.s1, q.t1 },
            { x1, y0, q.s1, q.t0 }
        };

        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);
}