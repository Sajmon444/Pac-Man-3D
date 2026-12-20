/**
 * @file MazeScene.h
 * @brief Klasa ładująca i renderująca labirynt 3D, ruchomego Pac-Mana, duszki w zagrodzie oraz kamerę TPP za Pac-Manem.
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
     * @brief Wczytuje modele z katalogu assets/models (labirynt, Pac-Man z częściami szczęki, 4 duszki).
     * @param models_dir Ścieżka do katalogu zawierającego pliki .obj/.mtl.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    explicit MazeScene(const std::string& models_dir);

    /**
     * @brief Zwalnia zasoby OpenGL (VAO, VBO, shader).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    ~MazeScene();

    /**
     * @brief Aktualizuje automatyczny ruch Pac-Mana do przodu, skręty (Lewo/Prawo lub A/D), animację szczęki oraz reset.
     * @param delta_time Czas od ostatniej klatki w sekundach.
     * @param window     Wskaźnik na aktywne okno GLFW.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void update(float delta_time, GLFWwindow* window);

    /**
     * @brief Renderuje scenę 3D z animowanym Pac-Manem i duszkami z perspektywy kamery TPP.
     * @param window_width  Aktualna szerokość okna w pikselach.
     * @param window_height Aktualna wysokość okna w pikselach.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void render(int window_width, int window_height) const;

    /**
     * @brief Obraca kamerę wokół Pac-Mana na podstawie ruchu zablokowanego kursora myszy.
     * @param xpos Aktualna współrzędna X kursora.
     * @param ypos Aktualna współrzędna Y kursora.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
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
     * @brief Przywraca początkową pozycję Pac-Mana, fazę animacji oraz domyślne ustawienie kamery.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void reset_scene();

    /**
     * @brief Przywraca domyślne ustawienia kamery (takie jak po starcie gry) i przykleja ją za plecami Pac-Mana.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void reset_camera();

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
    MeshGPU pacman_body_mesh_;
    MeshGPU pacman_upper_jaw_mesh_;
    MeshGPU pacman_lower_jaw_mesh_;
    std::array<GhostActor, 4> ghosts_;
    std::vector<WallTriangle2D> wall_colliders_;

    int pacman_dir_;
    int queued_turn_;
    bool turn_left_was_pressed_;
    bool turn_right_was_pressed_;
    bool reverse_was_pressed_;
    float pacman_x_;
    float pacman_z_;
    float pacman_yaw_rad_;
    float pacman_chomp_phase_;
    float elapsed_time_;

    float cam_yaw_rad_;
    float cam_pitch_deg_;
    float cam_distance_;
    bool cam_follow_pacman_;

    float maze_min_x_; ///< Minimalna współrzędna X labiryntu.
    float maze_max_x_; ///< Maksymalna współrzędna X labiryntu.
    float maze_min_z_; ///< Minimalna współrzędna Z labiryntu.
    float maze_max_z_; ///< Maksymalna współrzędna Z labiryntu.

    bool first_mouse_;
    double last_mouse_x_;
    double last_mouse_y_;

    /**
     * @brief Wczytuje siatkę z pliku OBJ wraz z materiałami MTL oraz opcjonalnymi kolizjami ścian.
     * @param obj_path               Ścieżka do pliku .obj.
     * @param out_mesh               Docelowa struktura VAO/VBO na GPU.
     * @param collect_wall_colliders Czy zbierać trójkąty ścian do detekcji kolizji.
     * @return true w przypadku powodzenia wczytania modelu.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    bool load_obj_mesh(const std::string& obj_path, MeshGPU& out_mesh, bool collect_wall_colliders);

    /**
     * @brief Wczytuje model Pac-Mana z podziałem na korpus oraz górną i dolną szczękę do animacji.
     * @param obj_path Ścieżka do pliku pacman.obj.
     * @return true, jeśli udało się wczytać co najmniej jedną część modelu.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    bool load_pacman_meshes(const std::string& obj_path);

    /**
     * @brief Wysyła tablicę wierzchołków do bufora GPU i konfiguruje VAO/VBO.
     * @param vertices Wektor wierzchołków trójkątów.
     * @param out_mesh Docelowa struktura VAO/VBO.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void upload_mesh(const std::vector<Vertex>& vertices, MeshGPU& out_mesh) const;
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
     * @brief Przesuwa Pac-Mana w bieżącym kierunku kardynalnym bez ślizgania się po ścianach.
     * @param step_x Przesunięcie w osi X.
     * @param step_z Przesunięcie w osi Z.
     * @return true, jeśli Pac-Man wykonał ruch (nie zatrzymał się na ścianie).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    bool move_pacman_with_collisions(float step_x, float step_z);
};

#endif // MAZE_SCENE_H
