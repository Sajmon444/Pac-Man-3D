/**
* @file MenuRenderer.h
* @brief Klasa renderująca przyciski oraz napisy menu głównego w 2D.
* @date 2026-11-23
* @author Szymon Pawełczyk (39101)
*/

#ifndef MENU_RENDERER_H
#define MENU_RENDERER_H

#include "graphics/Shader.h"
#include "ui/TextRenderer.h"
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
     * @brief Renderuje przyciski menu głównego ("Start", "Opcje", "Exit").
     * @param selected_index Indeks wybranej opcji (0 = Start, 1 = Opcje, 2 = Exit).
     * @param window_width   Aktualna szerokość okna w pikselach.
     * @param window_height  Aktualna wysokość okna w pikselach.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void render(int selected_index, int window_width, int window_height) const;

    /**
     * @brief Renderuje ekran opcji z przełącznikiem trybu okienkowego / pełnoekranowego oraz przyciskiem powrotu.
     * @param selected_index Indeks wybranej pozycji (0 = Tryb wyświetlania, 1 = Powrót).
     * @param is_fullscreen  Aktualny stan trybu pełnoekranowego.
     * @param window_width   Aktualna szerokość okna w pikselach.
     * @param window_height  Aktualna wysokość okna w pikselach.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void render_options(int selected_index, bool is_fullscreen, int master_percent, int sfx_percent, int music_percent, int window_width, int window_height) const;

    /**
     * @brief Renderuje HUD w lewym górnym rogu podczas gry (3 serca życia oraz licznik punktów).
     * @param lives         Aktualna liczba żyć (0..3).
     * @param score         Aktualna liczba punktów.
     * @param window_width  Aktualna szerokość okna w pikselach.
     * @param window_height Aktualna wysokość okna w pikselach.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void render_hud(int lives, int score, int window_width, int window_height) const;

private:
    unsigned int vao_; ///< Obiekt tablicy wierzchołków (VAO).
    unsigned int vbo_; ///< Obiekt bufora wierzchołków (VBO).
    Shader* shader_;   ///< Wskaźnik na shader renderujący prostokąty UI.
    TextRenderer* text_renderer_; ///< Wskaźnik na renderer czcionek TrueType (.ttf).

    struct ButtonItem {
        float x;
        float y;
        float w;
        float h;
        const char* label;
    };

    /**
     * @brief Rysuje listę przycisków wraz z wyśrodkowanymi etykietami.
     * @param buttons       Tablica definicji przycisków.
     * @param count         Liczba przycisków w tablicy.
     * @param selected_index Indeks aktualnie zaznaczonego przycisku.
     * @param window_width  Aktualna szerokość okna w pikselach.
     * @param window_height Aktualna wysokość okna w pikselach.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void render_buttons(const ButtonItem* buttons, int count, int selected_index, int window_width, int window_height) const;

    /**
     * @brief Rysuje pojedynczy prostokątny przycisk o zadanych parametrach.
     * @param offset_x Przesunięcie środka przycisku na osi X.
    * @param offset_y Przesunięcie środka przycisku na osi Y.
    * @param width    Szerokość przycisku.
    * @param height   Wysokość przycisku.
    * @param is_active Flaga określająca, czy przycisk jest aktualnie podświetlony.
    */
    void draw_button(float offset_x, float offset_y, float width, float height, bool is_active) const;

    /**
     * @brief Rysuje prostokąt w zadanym kolorze RGB.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void draw_rect(float offset_x, float offset_y, float width, float height, float r, float g, float b) const;

    /**
     * @brief Rysuje pikselowe serce życia w zadanym punkcie NDC.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void draw_heart(float center_x, float center_y, float height_ndc, float aspect, bool filled) const;
};

#endif // MENU_RENDERER_H