/**
 * @file MazeScene.cpp
 * @brief Implementacja sceny 3D z labiryntem, duszkami w zagrodzie i kamerą zza pleców Pac-Mana.
 */

#include "game/MazeScene.h"
#include "graphics/ObjLoader.h"
#include "graphics/SceneShaders.h"
#include "math/Math3D.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>

/**
 * @brief Inicjalizuje scenę 3D, wczytując labirynt, animowanego Pac-Mana (korpus i szczęki) oraz duszki.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
MazeScene::MazeScene(const std::string& models_dir)
    : shader_(nullptr),
      elapsed_time_(0.0f) {
    shader_ = new Shader(kSceneVertexShaderSrc, kSceneFragmentShaderSrc);

    const std::string base = (!models_dir.empty() && (models_dir.back() == '/' || models_dir.back() == '\\'))
        ? models_dir
        : models_dir + "/";

    load_obj_mesh(base + "maze.obj", maze_mesh_, true);
    collider_.finalize_bounds_if_empty();
    pacman_.load(base + "pacman.obj");

    // 4 duszki w środkowej zagrodzie (X: [-3, 3], Z: [-1, 1]) stojące na podłodze Y = -1.0
    const char* ghost_files[4] = { "ghost_r.obj", "ghost_b.obj", "ghost_g.obj", "ghost_y.obj" };
    const float ghost_x[4] = { -2.10f, -0.70f, 0.70f, 2.10f };
    for (int i = 0; i < 4; ++i) {
        load_obj_mesh(base + ghost_files[i], ghosts_[i].mesh, false);
        ghosts_[i].x = ghost_x[i];
        ghosts_[i].z = 0.0f;
        ghosts_[i].phase = static_cast<float>(i) * 1.4f;
    }

    // Zamknięcie bramki zagrody przed Pac-Manem (X in [-1, 1], Z in [-3, -1])
    collider_.add_wall_collider(-1.0f, -3.0f, 1.0f, -3.0f, 1.0f, -1.0f);
    collider_.add_wall_collider(-1.0f, -3.0f, 1.0f, -1.0f, -1.0f, -1.0f);
}

/**
 * @brief Zwalnia zasoby OpenGL (shader oraz siatki labiryntu, Pac-Mana i duszków).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
MazeScene::~MazeScene() {
    delete shader_;
    destroy_mesh(maze_mesh_);
    for (auto& g : ghosts_) {
        destroy_mesh(g.mesh);
    }
}

/**
 * @brief Wczytuje geometrię OBJ, materiały MTL (z awaryjnym dopasowaniem pliku .mtl) oraz kolizje ścian.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool MazeScene::load_obj_mesh(const std::string& obj_path, MeshGPU& out_mesh, bool collect_wall_colliders) {
    std::vector<Vertex> vertices;
    bool ok = parse_obj_triangles(obj_path, [&](const std::string& active_object, const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& n, const MaterialColor& tri_mat) {
        vertices.push_back({ p0.x, p0.y, p0.z, n.x, n.y, n.z, tri_mat.dr, tri_mat.dg, tri_mat.db, tri_mat.er, tri_mat.eg, tri_mat.eb });
        vertices.push_back({ p1.x, p1.y, p1.z, n.x, n.y, n.z, tri_mat.dr, tri_mat.dg, tri_mat.db, tri_mat.er, tri_mat.eg, tri_mat.eb });
        vertices.push_back({ p2.x, p2.y, p2.z, n.x, n.y, n.z, tri_mat.dr, tri_mat.dg, tri_mat.db, tri_mat.er, tri_mat.eg, tri_mat.eb });

        // Korpus labiryntu w maze.obj to obiekt "Cube" (ściany sięgają do y ~ 6.5)
        if (collect_wall_colliders && active_object == "Cube") {
            collider_.expand_bounds(p0.x, p0.z);
            collider_.expand_bounds(p1.x, p1.z);
            collider_.expand_bounds(p2.x, p2.z);

            if (p0.y > 6.0f && p1.y > 6.0f && p2.y > 6.0f) {
                collider_.add_wall_collider(p0.x, p0.z, p1.x, p1.z, p2.x, p2.z);
            }
        }
    });

    if (!ok) {
        return false;
    }

    if (vertices.empty()) {
        std::cerr << "Model nie zawiera żadnych trójkątów: " << obj_path << "\n";
        return false;
    }

    upload_mesh(vertices, out_mesh);
    std::cout << "[SCENA] Wczytano model (" << out_mesh.vertex_count / 3 << " trojkatow): " << obj_path << "\n";
    return true;
}

/**
 * @brief Przywraca domyślne ustawienia kamery (takie jak po starcie gry) i przykleja ją za plecami Pac-Mana.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::reset_camera() {
    camera_.reset(pacman_.yaw_rad());
}

/**
 * @brief Przywraca początkową pozycję Pac-Mana, fazę animacji szczęki oraz domyślne ustawienie kamery.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::reset_scene() {
    pacman_.reset();
    reset_camera();
}

/**
 * @brief Aktualizuje ruch Pac-Mana 1:1 jak w oryginalnej grze 2D (4 kierunki, kolejkowanie skrętu 90°, brak ślizgania).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::update(float delta_time, GLFWwindow* window) {
    elapsed_time_ += delta_time;

    pacman_.update(delta_time, window, collider_);
    camera_.update_follow(delta_time, pacman_.yaw_rad());

    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS) {
        reset_camera();
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        reset_scene();
    }
}

/**
 * @brief Obsługuje zdarzenia przycisków myszy w trakcie rozgrywki (kamera obraca się bez przytrzymania).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::on_mouse_button(int button, int action) {
    (void)button;
    (void)action;
}

/**
 * @brief Obraca kamerę wokół Pac-Mana na podstawie przemieszczenia zablokowanego kursora myszy.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::on_cursor_pos(double xpos, double ypos) {
    camera_.on_cursor_pos(xpos, ypos);
}

/**
 * @brief Przybliża i oddala kamerę kółkiem myszy w zakresie [kMinCamDistance, kMaxCamDistance].
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::on_scroll(double yoffset) {
    camera_.on_scroll(yoffset);
}

/**
 * @brief Renderuje labirynt, animowanego Pac-Mana (korpus i ruchome szczęki) oraz duszki w zagrodzie.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::render(int window_width, int window_height) const {
    if (maze_mesh_.vao == 0 || window_width <= 0 || window_height <= 0) {
        return;
    }

    Vec3 eye{};
    float view[16];
    float proj[16];
    float model[16];
    camera_.compute_view_projection(
        pacman_.x(), pacman_.z(), window_width, window_height, collider_, eye, view, proj);

    glEnable(GL_DEPTH_TEST);
    shader_->use();
    shader_->set_mat4("uView", view);
    shader_->set_mat4("uProj", proj);
    shader_->set_vec3("uViewPos", eye.x, eye.y, eye.z);

    // 1. Nieruchomy labirynt
    make_identity(model);
    shader_->set_mat4("uModel", model);
    glBindVertexArray(maze_mesh_.vao);
    glDrawArrays(GL_TRIANGLES, 0, maze_mesh_.vertex_count);

    // 2. Ruchomy i animowany Pac-Man na podłodze labiryntu
    pacman_.render(*shader_);

    // 3. Duszki w początkowej zagrodzie w środku labiryntu
    for (const auto& g : ghosts_) {
        render_ghost(g, elapsed_time_, *shader_);
    }

    glBindVertexArray(0);
    glDisable(GL_DEPTH_TEST);
}
