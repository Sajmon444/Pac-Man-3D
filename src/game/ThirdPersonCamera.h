/**
 * @file ThirdPersonCamera.h
 * @brief Kamera trzecioosobowa (TPP) podążająca za Pac-Manem z obsługą myszy i spring-armem.
 */

#ifndef THIRD_PERSON_CAMERA_H
#define THIRD_PERSON_CAMERA_H

#include "math/Math3D.h"

class MazeCollider;

/**
 * @class ThirdPersonCamera
 * @brief Zarządza orientacją, dystansem oraz obliczaniem macierzy widoku i projekcji kamery TPP.
 */
class ThirdPersonCamera {
public:
    ThirdPersonCamera();

    /**
     * @brief Przywraca domyślne ustawienia kamery i przykleja ją za plecami Pac-Mana.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void reset(float target_yaw_rad);

    /**
     * @brief Płynnie dopasowuje kąt kamery do kierunku Pac-Mana, gdy tryb śledzenia jest aktywny.
     */
    void update_follow(float delta_time, float target_yaw_rad);

    /**
     * @brief Obraca kamerę wokół Pac-Mana na podstawie przemieszczenia zablokowanego kursora myszy.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void on_cursor_pos(double xpos, double ypos);

    /**
     * @brief Przybliża i oddala kamerę kółkiem myszy w zakresie [kMinCamDistance, kMaxCamDistance].
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void on_scroll(double yoffset);

    /**
     * @brief Oblicza pozycję kamery (ze spring-armem względem ścian), macierz widoku oraz projekcji.
     */
    void compute_view_projection(
        float target_x,
        float target_z,
        int window_width,
        int window_height,
        const MazeCollider& collider,
        Vec3& out_eye,
        float* out_view,
        float* out_proj) const;

private:
    float yaw_rad_;
    float pitch_deg_;
    float distance_;
    bool follow_pacman_;
    bool first_mouse_;
    double last_mouse_x_;
    double last_mouse_y_;
};

#endif // THIRD_PERSON_CAMERA_H
