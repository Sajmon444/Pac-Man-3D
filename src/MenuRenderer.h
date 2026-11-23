/**
* @file MenuRenderer.h
* @brief Klasa renderująca przyciski oraz napisy menu głównego w 2D.
* @date 2026-11-23
* @author Szymon Pawełczyk (39101)
*/

#ifndef MENU_RENDERER_H
#define MENU_RENDERER_H

#include "Shader.h"
#include "TextRenderer.h"
#include <string>

/**
* @class MenuRenderer
* @brief Zarządza geometrią (VAO/VBO) oraz rysowaniem przycisków menu (Start, Exit).
*/
class MenuRenderer {
public:
    /**
    * @brief Inicjalizuje bufory wierzchołków, shader UI oraz ładuje czcionkę z dysku.
    * @param font_path Ścieżka względna do pliku czcionki .ttf w projekcie.
    */
    explicit MenuRenderer(const std::string& font_path);

    /**
    * @brief Zwalnia zasoby VAO, VBO oraz shadera.
    */
    ~MenuRenderer();

    /**
     * @brief Renderuje przyciski menu wraz z wyśrodkowanymi napisami "Start" oraz "Exit".
     * @param selected_index Indeks wybranej opcji (0 = Start, 1 = Exit).
     * @param window_width  Aktualna szerokość okna w pikselach.
     * @param window_height Aktualna wysokość okna w pikselach.
     */
    void render(int selected_index, int window_width, int window_height) const;

private:
    unsigned int vao_; ///< Obiekt tablicy wierzchołków (VAO).
    unsigned int vbo_; ///< Obiekt bufora wierzchołków (VBO).
    Shader* shader_;   ///< Wskaźnik na shader renderujący prostokąty UI.
    TextRenderer* text_renderer_; ///< Wskaźnik na renderer czcionek TrueType (.ttf).

    /**
    * @brief Rysuje pojedynczy prostokątny przycisk o zadanych parametrach.
    * @param offset_x Przesunięcie środka przycisku na osi X.
    * @param offset_y Przesunięcie środka przycisku na osi Y.
    * @param width    Szerokość przycisku.
    * @param height   Wysokość przycisku.
    * @param is_active Flaga określająca, czy przycisk jest aktualnie podświetlony.
    */
    void draw_button(float offset_x, float offset_y, float width, float height, bool is_active) const;
};

#endif // MENU_RENDERER_H