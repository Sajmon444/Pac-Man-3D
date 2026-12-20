/**
 * @file TextRenderer.h
 * @brief Klasa renderująca tekst z plików czcionek TrueType (.ttf).
 * @date 2026-11-23
 * @author Szymon Pawełczyk (39101)
 */

#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#include "graphics/Shader.h"
#include "stb_truetype.h"
#include <string>

/**
 * @class TextRenderer
 * @brief Ładuje czcionkę TrueType (.ttf) do atlasu tekstur OpenGL i renderuje napisy 2D.
 */
class TextRenderer {
public:
    /**
     * @brief Inicjalizuje renderer tekstu i ładuje wskazaną czcionkę .ttf.
     * @param font_path Ścieżka do pliku czcionki .ttf TrueType.
     * @param font_size Wysokość czcionki w pikselach.
     */
    TextRenderer(const std::string& font_path, float font_size);

    /**
     * @brief Zwalnia zasoby tekstury czcionki, VAO, VBO oraz shadera.
     */
    ~TextRenderer();

    /**
     * @brief Renderuje tekst wyśrodkowany wokół podanych współrzędnych w przestrzeni NDC z opcjonalną skalą.
     * @param text          Ciąg znaków do wyświetlenia.
     * @param center_x      Współrzędna X środka napisu.
     * @param center_y      Współrzędna Y środka napisu.
     * @param window_width  Aktualna szerokość okna w pikselach.
     * @param window_height Aktualna wysokość okna w pikselach.
     * @param r             Składowa czerwona koloru tekstu.
     * @param g             Składowa zielona koloru tekstu.
     * @param b             Składowa niebieska koloru tekstu.
     * @param scale         Skala rozmiaru czcionki (domyślnie 1.0f).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void render_text_centered(const std::string& text, float center_x, float center_y, int window_width, int window_height, float r, float g, float b, float scale = 1.0f) const;

private:
    unsigned int texture_id_;        ///< Identyfikator tekstury atlasu znaków w OpenGL.
    unsigned int vao_;               ///< Obiekt tablicy wierzchołków dla znaków.
    unsigned int vbo_;               ///< Dynamiczny bufor wierzchołków dla pojedynczego znaku.
    Shader* shader_;                 ///< Shader renderujący tekstury znaków z kanałem alfa.
    stbtt_bakedchar char_data_[96];  ///< Dane metryczne wypalonych znaków ASCII (od 32 do 127).
};

#endif // TEXT_RENDERER_H