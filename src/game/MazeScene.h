/**
 * @file MazeScene.h
 * @brief Klasa ładująca i renderująca labirynt 3D, ruchomego Pac-Mana, duszki w zagrodzie oraz kamerę TPP za Pac-Manem.
 */

#ifndef MAZE_SCENE_H
#define MAZE_SCENE_H

#include "game/Ghost.h"
#include "game/Pacman.h"
#include "game/ThirdPersonCamera.h"
#include "graphics/Mesh.h"
#include "graphics/Shader.h"
#include "physics/MazeCollider.h"
#include <array>
#include <string>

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
    bool pacman_is_moving() const { return pacman_.is_moving(); }

private:
    Shader* shader_;
    MeshGPU maze_mesh_;
    Pacman pacman_;
    std::array<GhostActor, 4> ghosts_;
    MazeCollider collider_;
    ThirdPersonCamera camera_;
    float elapsed_time_;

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
};

#endif // MAZE_SCENE_H
