/**
 * @file MazeScene.h
 * @brief Klasa ładująca i renderująca labirynt 3D, ruchomego Pac-Mana, duszki w zagrodzie oraz kamerę TPP za Pac-Manem.
 * @date 2026-12-20
 * @author Szymon Pawełczyk (39101)
 */

#ifndef MAZE_SCENE_H
#define MAZE_SCENE_H

#include "Shader.h"
#include <array>
#include <string>
#include <vector>

struct GLFWwindow;

/**
 * @class MazeScene
 * @brief Zarządza geometrią 3D labiryntu, modelem Pac-Mana, duszkami w zagrodzie, kolizjami i kamerą za Pac-Manem.
 */
class MazeScene {
public:
    /**
     * @brief Wczytuje modele z katalogu assets/models (labirynt, Pac-Man, 4 duszki).
     * @param models_dir Ścieżka do katalogu zawierającego pliki .obj/.mtl.
     */
    explicit MazeScene(const std::string& models_dir);

    /**
     * @brief Zwalnia zasoby OpenGL (VAO, VBO, shader).
     */
    ~MazeScene();

    /**
     * @brief Aktualizuje ruch Pac-Mana oraz kierunek kamery (W/S/A/D lub strzałki) z kolizjami ścian.
     * @param delta_time Czas od ostatniej klatki w sekundach.
     * @param window     Wskaźnik na aktywne okno GLFW.
     */
    void update(float delta_time, GLFWwindow* window);

    /**
     * @brief Renderuje scenę 3D z perspektywy kamery umieszczonej za plecami Pac-Mana wewnątrz labiryntu.
     * @param window_width  Aktualna szerokość okna w pikselach.
     * @param window_height Aktualna wysokość okna w pikselach.
     */
    void render(int window_width, int window_height) const;

    /**
     * @brief Obraca kamerę za pomocą przeciągania myszą w trakcie gry.
     * @param xpos Aktualna współrzędna X kursora.
     * @param ypos Aktualna współrzędna Y kursora.
     */
    void on_cursor_pos(double xpos, double ypos);

    /**
     * @brief Rozpoczyna lub kończy obrót kamery przy wciśnięciu/puszczeniu przycisku myszy.
     * @param button Kod przycisku myszy GLFW.
     * @param action Akcja przycisku (GLFW_PRESS / GLFW_RELEASE).
     */
    void on_mouse_button(int button, int action);

    /**
     * @brief Reguluje dystans kamery za Pac-Manem za pomocą kółka myszy.
     * @param yoffset Przesunięcie rolki myszy w pionie.
     */
    void on_scroll(double yoffset);

    /**
     * @brief Przywraca początkową pozycję Pac-Mana oraz domyślne ustawienie kamery.
     */
    void reset_scene();

private:
    struct Vertex {
        float px, py, pz;
        float nx, ny, nz;
        float dr, dg, db;
        float er, eg, eb;
    };

    struct MeshGPU {
        unsigned int vao = 0;
        unsigned int vbo = 0;
        int vertex_count = 0;
    };

    struct WallTriangle2D {
        float ax, az;
        float bx, bz;
        float cx, cz;
        float min_x, max_x;
        float min_z, max_z;
    };

    struct GhostActor {
        MeshGPU mesh;
        float x = 0.0f;
        float z = 0.0f;
        float phase = 0.0f;
    };

    Shader* shader_;
    MeshGPU maze_mesh_;
    MeshGPU pacman_mesh_;
    std::array<GhostActor, 4> ghosts_;
    std::vector<WallTriangle2D> wall_colliders_;

    float pacman_x_;
    float pacman_z_;
    float pacman_yaw_rad_;
    float elapsed_time_;

    float cam_yaw_rad_;
    float cam_pitch_deg_;
    float cam_distance_;

    float maze_min_x_; ///< Minimalna współrzędna X labiryntu.
    float maze_max_x_; ///< Maksymalna współrzędna X labiryntu.
    float maze_min_z_; ///< Minimalna współrzędna Z labiryntu.
    float maze_max_z_; ///< Maksymalna współrzędna Z labiryntu.

    bool dragging_;
    double last_mouse_x_;
    double last_mouse_y_;

    bool load_obj_mesh(const std::string& obj_path, MeshGPU& out_mesh, bool collect_wall_colliders);
    void destroy_mesh(MeshGPU& mesh) const;

    /**
     * @brief Dodaje trójkąt ściany labiryntu do listy kolizji 2D wraz z jego obwiednią AABB.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void add_wall_collider(float ax, float az, float bx, float bz, float cx, float cz);

    /**
     * @brief Sprawdza kolizję okręgu (Pac-Man lub kamera) ze ścianami i granicami labiryntu.
     * @param x      Współrzędna X środka okręgu.
     * @param z      Współrzędna Z środka okręgu.
     * @param radius Promień kolizji.
     * @return true, jeśli występuje kolizja z labiryntem.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    bool collides_with_walls(float x, float z, float radius) const;

    /**
     * @brief Przesuwa Pac-Mana o zadany krok z niezależnym ślizganiem w osiach X i Z przy kolizji ze ścianą.
     * @param step_x Przesunięcie w osi X.
     * @param step_z Przesunięcie w osi Z.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void move_pacman_with_collisions(float step_x, float step_z);
};

#endif // MAZE_SCENE_H
