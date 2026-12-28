/**
 * @file Pacman.cpp
 * @brief Implementacja logiki i renderowania Pac-Mana.
 */

#include "game/Pacman.h"
#include "game/SceneConstants.h"
#include "graphics/ObjLoader.h"
#include "graphics/Shader.h"
#include "math/Math3D.h"
#include "physics/MazeCollider.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <iostream>
#include <vector>

namespace {
    /**
     * @brief Wyznacza macierz modelu dla szczęki Pac-Mana obracanej wokół zawiasu Y przed skalowaniem i transformacją świata.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void make_pacman_jaw_transform(
        float tx,
        float ty,
        float tz,
        float yaw_rad,
        float scale,
        float hinge_y,
        float jaw_pitch_rad,
        float* out) {
        float world[16];
        float to_hinge[16];
        float rot_x[16];
        float from_hinge[16];
        float tmp[16];

        make_transform_y(tx, ty, tz, yaw_rad, world, scale);
        make_translation(0.0f, -hinge_y, 0.0f, to_hinge);
        make_rotation_x(jaw_pitch_rad, rot_x);
        make_translation(0.0f, hinge_y, 0.0f, from_hinge);

        mat4_mul(rot_x, to_hinge, tmp);
        mat4_mul(from_hinge, tmp, tmp);
        mat4_mul(world, tmp, out);
    }
}

Pacman::Pacman()
    : dir_(0),
      queued_turn_(0),
      turn_left_was_pressed_(false),
      turn_right_was_pressed_(false),
      reverse_was_pressed_(false),
      x_(kPacmanStartX),
      z_(kPacmanStartZ),
      yaw_rad_(kDefaultCamYawRad),
      chomp_phase_(0.0f),
      is_moving_(false) {
}

Pacman::~Pacman() {
    destroy_mesh(body_mesh_);
    destroy_mesh(upper_jaw_mesh_);
    destroy_mesh(lower_jaw_mesh_);
}

/**
 * @brief Wczytuje model Pac-Mana z podziałem na korpus (OBSphere.002/003) oraz górną (OBSphere.004) i dolną szczękę (OBSphere.005).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool Pacman::load(const std::string& obj_path) {
    std::vector<Vertex> body_verts;
    std::vector<Vertex> upper_jaw_verts;
    std::vector<Vertex> lower_jaw_verts;

    bool ok = parse_obj_triangles(obj_path, [&](const std::string& active_object, const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& n, const MaterialColor& tri_mat) {
        std::vector<Vertex>* target = &body_verts;
        if (active_object == "OBSphere.004") {
            target = &upper_jaw_verts;
        } else if (active_object == "OBSphere.005") {
            target = &lower_jaw_verts;
        }
        target->push_back({ p0.x, p0.y, p0.z, n.x, n.y, n.z, tri_mat.dr, tri_mat.dg, tri_mat.db, tri_mat.er, tri_mat.eg, tri_mat.eb });
        target->push_back({ p1.x, p1.y, p1.z, n.x, n.y, n.z, tri_mat.dr, tri_mat.dg, tri_mat.db, tri_mat.er, tri_mat.eg, tri_mat.eb });
        target->push_back({ p2.x, p2.y, p2.z, n.x, n.y, n.z, tri_mat.dr, tri_mat.dg, tri_mat.db, tri_mat.er, tri_mat.eg, tri_mat.eb });
    });

    if (!ok) {
        return false;
    }

    upload_mesh(body_verts, body_mesh_);
    upload_mesh(upper_jaw_verts, upper_jaw_mesh_);
    upload_mesh(lower_jaw_verts, lower_jaw_mesh_);

    int total_tris = (body_mesh_.vertex_count + upper_jaw_mesh_.vertex_count + lower_jaw_mesh_.vertex_count) / 3;
    std::cout << "[SCENA] Wczytano animowanego Pac-Mana (" << total_tris << " trojkatow): " << obj_path << "\n";
    return total_tris > 0;
}

void Pacman::reset() {
    dir_ = 0;
    queued_turn_ = 0;
    turn_left_was_pressed_ = false;
    turn_right_was_pressed_ = false;
    reverse_was_pressed_ = false;
    x_ = kPacmanStartX;
    z_ = kPacmanStartZ;
    yaw_rad_ = kDefaultCamYawRad;
    chomp_phase_ = 0.0f;
    is_moving_= false;
}

bool Pacman::move_with_collisions(float step_x, float step_z, const MazeCollider& collider) {
    if (!collider.collides_with_walls(x_ + step_x, z_ + step_z, kPacmanRadius)) {
        x_ += step_x;
        z_ += step_z;
        return true;
    }

    // Dociągnięcie dokładnie do ściany bez ślizgania się w bok
    float lo = 0.0f;
    float hi = 1.0f;
    for (int i = 0; i < 4; ++i) {
        float mid = 0.5f * (lo + hi);
        if (!collider.collides_with_walls(x_ + step_x * mid, z_ + step_z * mid, kPacmanRadius)) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    if (lo > 0.05f) {
        x_ += step_x * lo;
        z_ += step_z * lo;
    }
    return false;
}

void Pacman::update(float delta_time, GLFWwindow* window, const MazeCollider& collider) {
    const bool left_down = (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS);
    const bool right_down = (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS);
    const bool reverse_down = (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS);

    if (left_down && !turn_left_was_pressed_) {
        queued_turn_ = 1;
    }
    if (right_down && !turn_right_was_pressed_) {
        queued_turn_ = -1;
    }
    if (reverse_down && !reverse_was_pressed_) {
        dir_ = (dir_ + 2) & 3;
        queued_turn_ = 0;
    }
    turn_left_was_pressed_ = left_down;
    turn_right_was_pressed_ = right_down;
    reverse_was_pressed_ = reverse_down;

    auto dir_vector = [](int dir, float& out_x, float& out_z) {
        static constexpr float kDirX[4] = { 0.0f, 1.0f, 0.0f, -1.0f };
        static constexpr float kDirZ[4] = { 1.0f, 0.0f, -1.0f, 0.0f };
        out_x = kDirX[dir & 3];
        out_z = kDirZ[dir & 3];
    };

    // Próba wykonania zakolejkowanego skrętu o 90 stopni z wyrównaniem do osi korytarza
    if (queued_turn_ != 0) {
        const int new_dir = (dir_ + queued_turn_ + 4) & 3;
        float new_fx = 0.0f;
        float new_fz = 0.0f;
        dir_vector(new_dir, new_fx, new_fz);

        float snap_x = x_;
        float snap_z = z_;
        if (dir_ == 0 || dir_ == 2) {
            if (std::abs(z_ - std::round(z_)) <= 0.45f) {
                snap_z = std::round(z_);
            }
        } else {
            if (std::abs(x_ - std::round(x_)) <= 0.45f) {
                snap_x = std::round(x_);
            }
        }

        if (!collider.collides_with_walls(snap_x, snap_z, kPacmanRadius) &&
            !collider.collides_with_walls(snap_x + new_fx * 0.35f, snap_z + new_fz * 0.35f, kPacmanRadius)) {
            x_ = snap_x;
            z_ = snap_z;
            dir_ = new_dir;
            queued_turn_ = 0;
        }
    }

    yaw_rad_ = static_cast<float>(dir_) * (kPi * 0.5f);

    // Pac-Man automatycznie porusza się do przodu i zatrzymuje na ścianie
    float fwd_x = 0.0f;
    float fwd_z = 0.0f;
    dir_vector(dir_, fwd_x, fwd_z);
    const float step_x = fwd_x * kPacmanSpeed * delta_time;
    const float step_z = fwd_z * kPacmanSpeed * delta_time;
    const bool is_moving = move_with_collisions(step_x, step_z, collider);
    is_moving_ = is_moving;

    const float chomp_speed = is_moving ? kPacmanMoveChompSpeed : kPacmanIdleChompSpeed;
    chomp_phase_ += delta_time * chomp_speed;
}

void Pacman::render(const Shader& shader) const {
    float model[16];
    const float mouth_open_rad = 0.5f * (1.0f - std::cos(chomp_phase_)) * kPacmanMaxMouthAngleRad;
    if (body_mesh_.vao != 0) {
        make_transform_y(x_, kFloorY, z_, yaw_rad_, model, kPacmanScale);
        shader.set_mat4("uModel", model);
        glBindVertexArray(body_mesh_.vao);
        glDrawArrays(GL_TRIANGLES, 0, body_mesh_.vertex_count);
    }
    if (upper_jaw_mesh_.vao != 0) {
        make_pacman_jaw_transform(x_, kFloorY, z_, yaw_rad_, kPacmanScale, kPacmanJawHingeY, -mouth_open_rad, model);
        shader.set_mat4("uModel", model);
        glBindVertexArray(upper_jaw_mesh_.vao);
        glDrawArrays(GL_TRIANGLES, 0, upper_jaw_mesh_.vertex_count);
    }
    if (lower_jaw_mesh_.vao != 0) {
        make_pacman_jaw_transform(x_, kFloorY, z_, yaw_rad_, kPacmanScale, kPacmanJawHingeY, mouth_open_rad, model);
        shader.set_mat4("uModel", model);
        glBindVertexArray(lower_jaw_mesh_.vao);
        glDrawArrays(GL_TRIANGLES, 0, lower_jaw_mesh_.vertex_count);
    }
}
