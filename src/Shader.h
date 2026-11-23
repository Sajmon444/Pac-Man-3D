/**
 * @file Shader.h
 * @brief Klasa pomocnicza do kompilacji i zarządzania shaderami.
 * @date 2026-11-23
 * @author Szymon Pawełczyk (39101)
 */

#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h>
#include <string>

/**
 * @class Shader
 * @brief Hermetyzuje program shaderów OpenGL (Vertex + Fragment Shader).
 */
class Shader {
public:
    unsigned int ID; ///< Identyfikator programu shaderów.

    /**
     * @brief Kompiluje shadery z podanych kodów źródłowych i linkuje program.
     * @param vertex_src   Kod źródłowy Vertex Shadera.
     * @param fragment_src Kod źródłowy Fragment Shadera.
     */
    Shader(const char* vertex_src, const char* fragment_src);

    /**
     * @brief Zwalnia zasoby programu shaderów w pamięci GPU.
     */
    ~Shader();

    /**
     * @brief Aktywuje program shaderów do użycia w bieżącym kontekście.
     */
    void use() const;

    /**
     * @brief Ustawia zmienną uniform typu vec3 (kolor RGB).
     * @param name Nazwa zmiennej uniform w shaderze.
     * @param r    Kolor czerwony
     * @param g    Kolor zielony
     * @param b    Kolor niebieski
     */
    void set_vec3(const std::string& name, float r, float g, float b) const;

    /**
     * @brief Ustawia zmienną uniform typu vec2 (przesunięcie lub skala).
     * @param name Nazwa zmiennej uniform w shaderze.
     * @param x    Wartość osi X.
     * @param y    Wartość osi Y.
     */
    void set_vec2(const std::string& name, float x, float y) const;

private:
    /**
     * @brief Sprawdza błędy kompilacji shadera lub linkowania programu.
     * @param shader Identyfikator shadera lub programu.
     * @param type   Typ sprawdzanego obiektu ("VERTEX", "FRAGMENT" lub "PROGRAM").
     */
    void check_compile_errors(unsigned int shader, const std::string& type) const;
};

#endif // SHADER_H