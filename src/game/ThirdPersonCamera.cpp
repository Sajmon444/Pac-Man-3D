/**
 * @file ThirdPersonCamera.cpp
 * @brief Implementacja kamery trzecioosobowej (TPP).
 */

#include "game/ThirdPersonCamera.h"
#include "game/SceneConstants.h"
#include "physics/MazeCollider.h"
#include <algorithm>
#include <cmath>

ThirdPersonCamera::ThirdPersonCamera()
    : yaw_rad_(kDefaultCamYawRad),
      pitch_deg_(kDefaultCamPitchDeg),
      distance_(kDefaultCamDistance),
      follow_pacman_(true),
      first_mouse_(true),
      last_mouse_x_(0.0),
      last_mouse_y_(0.0) {
}

void ThirdPersonCamera::reset(float target_yaw_rad) {
    yaw_rad_ = target_yaw_rad;
    pitch_deg_ = kDefaultCamPitchDeg;
    distance_ = kDefaultCamDistance;
    follow_pacman_ = true;
    first_mouse_ = true;
}

void ThirdPersonCamera::update_follow(float delta_time, float target_yaw_rad) {
    if (follow_pacman_) {
        float diff = target_yaw_rad - yaw_rad_;
        while (diff > kPi) diff -= 2.0f * kPi;
        while (diff < -kPi) diff += 2.0f * kPi;
        const float blend = std::min(1.0f, delta_time * 10.0f);
        yaw_rad_ += diff * blend;
    }
}

void ThirdPersonCamera::on_cursor_pos(double xpos, double ypos) {
    if (first_mouse_) {
        last_mouse_x_ = xpos;
        last_mouse_y_ = ypos;
        first_mouse_ = false;
        return;
    }

    double dx = xpos - last_mouse_x_;
    double dy = ypos - last_mouse_y_;
    last_mouse_x_ = xpos;
    last_mouse_y_ = ypos;

    if (std::abs(dx) > 1.5 || std::abs(dy) > 1.5) {
        follow_pacman_ = false;
    }
    if (!follow_pacman_) {
        yaw_rad_ -= static_cast<float>(dx) * 0.004f;
        pitch_deg_ = std::max(5.0f, std::min(75.0f, pitch_deg_ + static_cast<float>(dy) * 0.18f));
    }
}

void ThirdPersonCamera::on_scroll(double yoffset) {
    distance_ = std::max(kMinCamDistance, std::min(kMaxCamDistance, distance_ - static_cast<float>(yoffset) * 0.8f));
}

void ThirdPersonCamera::compute_view_projection(
    float target_x,
    float target_z,
    int window_width,
    int window_height,
    const MazeCollider& collider,
    Vec3& out_eye,
    float* out_view,
    float* out_proj) const {
    // Docelowa pozycja kamery za plecami Pac-Mana (wewnątrz korytarza labiryntu)
    float pitch = pitch_deg_ * kPi / 180.0f;
    float horiz_dist = distance_ * std::cos(pitch);
    float vert_offset = distance_ * std::sin(pitch);

    float fwd_x = std::sin(yaw_rad_);
    float fwd_z = std::cos(yaw_rad_);

    float desired_eye_x = target_x - fwd_x * horiz_dist;
    float desired_eye_z = target_z - fwd_z * horiz_dist;
    float desired_eye_y = (kFloorY + 0.65f) + vert_offset;

    // Gdy kamera znajduje się ponad ścianami labiryntu, nie koliduje z nimi; w korytarzach działa spring-arm
    float safe_t = 1.0f;
    if (desired_eye_y <= kMazeTopY) {
        safe_t = 0.0f;
        constexpr int kRaySteps = 24;
        for (int i = 1; i <= kRaySteps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(kRaySteps);
            float test_x = target_x + (desired_eye_x - target_x) * t;
            float test_z = target_z + (desired_eye_z - target_z) * t;
            if (collider.collides_with_walls(test_x, test_z, 0.22f)) {
                break;
            }
            safe_t = t;
        }
        safe_t = std::max(0.22f, safe_t);
    }

    float eye_x = target_x + (desired_eye_x - target_x) * safe_t;
    float eye_z = target_z + (desired_eye_z - target_z) * safe_t;
    // Gdy ściana wymusi przybliżenie kamery w korytarzu, lekko unosimy ją ponad Pac-Mana
    float eye_y = (kFloorY + 0.65f) + vert_offset * safe_t + (1.0f - safe_t) * 0.75f;

    out_eye = { eye_x, eye_y, eye_z };
    // Punkt obserwacji wysunięty przed Pac-Mana, aby było widać więcej pola przed nim
    Vec3 target{
        target_x + fwd_x * kCamLookAheadDistance,
        kFloorY + 0.85f,
        target_z + fwd_z * kCamLookAheadDistance
    };
    Vec3 up{ 0.0f, 1.0f, 0.0f };

    make_look_at(out_eye, target, up, out_view);
    float aspect = static_cast<float>(window_width) / static_cast<float>(window_height);
    make_perspective(60.0f * kPi / 180.0f, aspect, 0.1f, 300.0f, out_proj);
}
