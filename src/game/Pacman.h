/**
 * @file Pacman.h
 * @brief Encja Pac-Mana: ładowanie modelu z podziałem na szczęki, ruch w 4 kierunkach, animacja i renderowanie.
 */

#ifndef PACMAN_H
#define PACMAN_H

#include "graphics/Mesh.h"
#include <string>

class MazeCollider;
class Shader;
struct GLFWwindow;

/**
 * @class Pacman
 * @brief Zarządza stanem, ruchem, kolizjami, animacją szczęki oraz renderowaniem modelu Pac-Mana.
 */
class Pacman {
public:
    Pacman();
    ~Pacman();

    /**
     * @brief Wczytuje model Pac-Mana z podziałem na korpus oraz górną i dolną szczękę do animacji.
     * @param obj_path Ścieżka do pliku pacman.obj.
     * @return true, jeśli udało się wczytać co najmniej jedną część modelu.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    bool load(const std::string& obj_path);

    void reset();

    /**
     * @brief Aktualizuje ruch Pac-Mana 1:1 jak w oryginalnej grze 2D (4 kierunki, kolejkowanie skrętu 90°, brak ślizgania).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void update(float delta_time, GLFWwindow* window, const MazeCollider& collider);

    void render(const Shader& shader) const;

    float x() const { return x_; }
    float z() const { return z_; }
    float yaw_rad() const { return yaw_rad_; }
    bool is_moving() const { return is_moving_; }

private:
    MeshGPU body_mesh_;
    MeshGPU upper_jaw_mesh_;
    MeshGPU lower_jaw_mesh_;

    int dir_;
    int queued_turn_;
    bool turn_left_was_pressed_;
    bool turn_right_was_pressed_;
    bool reverse_was_pressed_;
    float x_;
    float z_;
    float yaw_rad_;
    float chomp_phase_;
    bool is_moving_;

    /**
     * @brief Przesuwa Pac-Mana w bieżącym kierunku kardynalnym bez ślizgania się po ścianach.
     * @param step_x Przesunięcie w osi X.
     * @param step_z Przesunięcie w osi Z.
     * @return true, jeśli Pac-Man wykonał ruch (nie zatrzymał się na ścianie).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    bool move_with_collisions(float step_x, float step_z, const MazeCollider& collider);
};

#endif // PACMAN_H
