/**
- @file MenuRenderer.h
- @brief Klasa renderująca przyciski menu głównego w 2D.
- @date 2026-11-23
- @author Szymon Pawełczyk (39101)
 */

#ifndef MENU_RENDERER_H
#define MENU_RENDERER_H

#include "Shader.h"

/**
- @class MenuRenderer
- @brief Zarządza geometrią (VAO/VBO) oraz rysowaniem przycisków menu (Start, Exit).
 */
class MenuRenderer {
public:
    /**
    - @brief Inicjalizuje bufory wierzchołków oraz program shaderów dla interfejsu 2D.
     */
    MenuRenderer();

    /**
    - @brief Zwalnia zasoby VAO, VBO oraz shadera.
     */
    ~MenuRenderer();

    /**
    - @brief Renderuje przyciski menu z wyróżnieniem aktualnie zaznaczonej opcji.
    - @param selected_index Indeks wybranej opcji (0 = Start, 1 = Exit).
     */
    void render(int selected_index) const;

private:
    unsigned int vao_; ///< Obiekt tablicy wierzchołków (VAO).
    unsigned int vbo_; ///< Obiekt bufora wierzchołków (VBO).
    Shader* shader_;   ///< Wskaźnik na shader renderujący prostokąty UI.

    /**
    - @brief Rysuje pojedynczy prostokątny przycisk o zadanych parametrach.
    - @param offset_x Przesunięcie środka przycisku na osi X.
    - @param offset_y Przesunięcie środka przycisku na osi Y.
    - @param width    Szerokość przycisku.
    - @param height   Wysokość przycisku.
    - @param is_active Flaga określająca, czy przycisk jest aktualnie podświetlony.
     */
    void draw_button(float offset_x, float offset_y, float width, float height, bool is_active) const;
};

#endif // MENU_RENDERER_H