/**
 * @file MazeScene.cpp
 * @brief Implementacja sceny 3D z labiryntem, duszkami w zagrodzie i kamerą zza pleców Pac-Mana.
 */

#include "MazeScene.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <unordered_map>

namespace {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kFloorY = -1.0f;

    constexpr float kPacmanStartX = 0.0f;
    constexpr float kPacmanStartZ = -4.0f;
    constexpr float kPacmanScale = 1.24f;  ///< Skala modelu Pac-Mana dopasowana do korytarzy o szerokości 2.0.
    constexpr float kPacmanRadius = 0.95f; ///< Promień kolizji dopasowany do przeskalowanego Pac-Mana.
    constexpr float kPacmanSpeed = 8.5f;
    constexpr float kTurnSpeedRad = 3.2f;
    constexpr float kPacmanJawHingeY = 0.797f;
    constexpr float kPacmanMaxMouthAngleRad = 0.42f;
    constexpr float kPacmanIdleChompSpeed = 6.0f;
    constexpr float kPacmanMoveChompSpeed = 14.0f;

    // Kamera zza pleców 
    constexpr float kDefaultCamYawRad = 0.0f;
    constexpr float kDefaultCamPitchDeg = 32.0f;  ///< Domyślny kąt pochylenia kamery w stopniach (łatwy do edycji).
    constexpr float kDefaultCamDistance = 5.0f;   ///< Domyślne oddalenie kamery po starcie gry oraz po kliknięciu C.
    constexpr float kMinCamDistance = 2.0f;       ///< Minimalne przybliżenie kamery kółkiem myszy.
    constexpr float kMaxCamDistance = 12.0f;      ///< Maksymalne oddalenie kamery kółkiem myszy (łatwe do edycji).
    constexpr float kCamLookAheadDistance = 2.0f; ///< Przesunięcie punktu patrzenia przed Pac-Mana (więcej pola z przodu).
    constexpr float kMazeTopY = 6.75f;            ///< Wysokość powyżej górnej krawędzi ścian labiryntu.

    struct Vec3 {
        float x, y, z;
    };

    struct MaterialColor {
        float dr = 0.2f, dg = 0.2f, db = 0.2f;
        float er = 0.0f, eg = 0.0f, eb = 0.0f;
    };

    Vec3 vec_sub(const Vec3& a, const Vec3& b) {
        return { a.x - b.x, a.y - b.y, a.z - b.z };
    }

    Vec3 vec_cross(const Vec3& a, const Vec3& b) {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    float vec_dot(const Vec3& a, const Vec3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    Vec3 vec_normalize(const Vec3& v) {
        float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        if (len < 1e-6f) {
            return { 0.0f, 1.0f, 0.0f };
        }
        return { v.x / len, v.y / len, v.z / len };
    }

    void make_identity(float* out) {
        std::fill(out, out + 16, 0.0f);
        out[0] = out[5] = out[10] = out[15] = 1.0f;
    }

    /**
     * @brief Buduje macierz transformacji z przesunięciem, obrotem wokół osi Y oraz jednolitą skalą.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void make_transform_y(float tx, float ty, float tz, float yaw_rad, float* out, float scale = 1.0f) {
        make_identity(out);
        float c = std::cos(yaw_rad) * scale;
        float s = std::sin(yaw_rad) * scale;
        out[0] = c;
        out[2] = -s;
        out[5] = scale;
        out[8] = s;
        out[10] = c;
        out[12] = tx;
        out[13] = ty;
        out[14] = tz;
    }

    /**
     * @brief Mnoży dwie macierze 4x4 w układzie kolumnowym (out = a * b).
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void mat4_mul(const float* a, const float* b, float* out) {
        float res[16];
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += a[k * 4 + row] * b[col * 4 + k];
                }
                res[col * 4 + row] = sum;
            }
        }
        std::copy(res, res + 16, out);
    }

    /**
     * @brief Buduje macierz translacji 4x4.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void make_translation(float tx, float ty, float tz, float* out) {
        make_identity(out);
        out[12] = tx;
        out[13] = ty;
        out[14] = tz;
    }

    /**
     * @brief Buduje macierz obrotu wokół osi X.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    void make_rotation_x(float angle_rad, float* out) {
        make_identity(out);
        float c = std::cos(angle_rad);
        float s = std::sin(angle_rad);
        out[5] = c;
        out[6] = s;
        out[9] = -s;
        out[10] = c;
    }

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

    void make_perspective(float fov_rad, float aspect, float z_near, float z_far, float* out) {
        std::fill(out, out + 16, 0.0f);
        float tan_half = std::tan(fov_rad * 0.5f);
        out[0] = 1.0f / (aspect * tan_half);
        out[5] = 1.0f / tan_half;
        out[10] = -(z_far + z_near) / (z_far - z_near);
        out[11] = -1.0f;
        out[14] = -(2.0f * z_far * z_near) / (z_far - z_near);
    }

    void make_look_at(const Vec3& eye, const Vec3& target, const Vec3& up, float* out) {
        Vec3 f = vec_normalize(vec_sub(target, eye));
        Vec3 s = vec_normalize(vec_cross(f, up));
        Vec3 u = vec_cross(s, f);

        out[0] = s.x;  out[4] = s.y;  out[8]  = s.z;  out[12] = -vec_dot(s, eye);
        out[1] = u.x;  out[5] = u.y;  out[9]  = u.z;  out[13] = -vec_dot(u, eye);
        out[2] = -f.x; out[6] = -f.y; out[10] = -f.z; out[14] = vec_dot(f, eye);
        out[3] = 0.0f; out[7] = 0.0f; out[11] = 0.0f; out[15] = 1.0f;
    }

    int parse_obj_vertex_index(const std::string& token, int num_positions) {
        size_t slash = token.find('/');
        int idx = std::stoi(slash == std::string::npos ? token : token.substr(0, slash));
        if (idx < 0) {
            return num_positions + idx;
        }
        return idx - 1;
    }

    std::string directory_of(const std::string& path) {
        size_t pos = path.find_last_of("/\\");
        return (pos == std::string::npos) ? "" : path.substr(0, pos + 1);
    }

    std::unordered_map<std::string, MaterialColor> load_mtl(const std::string& mtl_path) {
        std::unordered_map<std::string, MaterialColor> materials;
        std::ifstream file(mtl_path);
        if (!file) {
            return materials;
        }

        std::string current_name;
        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string key;
            if (!(iss >> key)) {
                continue;
            }
            if (key == "newmtl") {
                iss >> current_name;
                materials[current_name] = MaterialColor{};
            } else if (key == "Kd" && !current_name.empty()) {
                iss >> materials[current_name].dr >> materials[current_name].dg >> materials[current_name].db;
            } else if (key == "Ke" && !current_name.empty()) {
                iss >> materials[current_name].er >> materials[current_name].eg >> materials[current_name].eb;
            }
        }
        return materials;
    }

    /**
     * @brief Wyznacza awaryjną ścieżkę pliku MTL o tej samej nazwie bazowej co plik OBJ.
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    std::string fallback_mtl_path(const std::string& obj_path) {
        size_t dot = obj_path.find_last_of('.');
        size_t slash = obj_path.find_last_of("/\\");
        if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) {
            return obj_path.substr(0, dot) + ".mtl";
        }
        return obj_path + ".mtl";
    }

    /**
     * @brief Dobiera kolorystykę trójkąta w stylu klasycznego Pac-Mana dla korpusu labiryntu ("Cube").
     * @author Szymon Pawełczyk (39101)
     * @date 2026-12-20
     */
    MaterialColor resolve_triangle_material(
        const std::string& active_object,
        const MaterialColor& active_mat,
        const Vec3& p0,
        const Vec3& p1,
        const Vec3& p2,
        const Vec3& normal) {
        if (active_object != "Cube") {
            return active_mat;
        }

        const bool is_floor = std::abs(p0.y - kFloorY) < 0.1f &&
                              std::abs(p1.y - kFloorY) < 0.1f &&
                              std::abs(p2.y - kFloorY) < 0.1f &&
                              std::abs(normal.y) > 0.7f;
        if (is_floor) {
            return { 0.03f, 0.05f, 0.14f, 0.0f, 0.0f, 0.02f };
        }

        return { 0.08f, 0.24f, 0.88f, 0.02f, 0.06f, 0.22f };
    }

    float dist_sq_point_segment_2d(float px, float pz, float ax, float az, float bx, float bz) {
        float abx = bx - ax;
        float abz = bz - az;
        float len_sq = abx * abx + abz * abz;
        if (len_sq < 1e-8f) {
            float dx = px - ax;
            float dz = pz - az;
            return dx * dx + dz * dz;
        }
        float t = ((px - ax) * abx + (pz - az) * abz) / len_sq;
        t = std::max(0.0f, std::min(1.0f, t));
        float cx = ax + t * abx;
        float cz = az + t * abz;
        float dx = px - cx;
        float dz = pz - cz;
        return dx * dx + dz * dz;
    }

    bool point_in_triangle_2d(float px, float pz, float ax, float az, float bx, float bz, float cx, float cz) {
        float d1 = (px - bx) * (az - bz) - (ax - bx) * (pz - bz);
        float d2 = (px - cx) * (bz - cz) - (bx - cx) * (pz - cz);
        float d3 = (px - ax) * (cz - az) - (cx - ax) * (pz - az);
        bool has_neg = (d1 < 0.0f) || (d2 < 0.0f) || (d3 < 0.0f);
        bool has_pos = (d1 > 0.0f) || (d2 > 0.0f) || (d3 > 0.0f);
        return !(has_neg && has_pos);
    }

    bool circle_intersects_triangle_2d(float px, float pz, float r, float ax, float az, float bx, float bz, float cx, float cz) {
        float min_x = std::min({ ax, bx, cx }) - r;
        float max_x = std::max({ ax, bx, cx }) + r;
        float min_z = std::min({ az, bz, cz }) - r;
        float max_z = std::max({ az, bz, cz }) + r;
        if (px < min_x || px > max_x || pz < min_z || pz > max_z) {
            return false;
        }
        if (point_in_triangle_2d(px, pz, ax, az, bx, bz, cx, cz)) {
            return true;
        }
        float r_sq = r * r;
        return dist_sq_point_segment_2d(px, pz, ax, az, bx, bz) <= r_sq ||
               dist_sq_point_segment_2d(px, pz, bx, bz, cx, cz) <= r_sq ||
               dist_sq_point_segment_2d(px, pz, cx, cz, ax, az) <= r_sq;
    }

    const char* kSceneVertexShaderSrc = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec3 aDiffuse;
        layout (location = 3) in vec3 aEmissive;

        uniform mat4 uModel;
        uniform mat4 uView;
        uniform mat4 uProj;

        out vec3 vFragPos;
        out vec3 vNormal;
        out vec3 vDiffuse;
        out vec3 vEmissive;

        void main() {
            vec4 worldPos = uModel * vec4(aPos, 1.0);
            vFragPos = worldPos.xyz;
            vNormal = mat3(uModel) * aNormal;
            vDiffuse = aDiffuse;
            vEmissive = aEmissive;
            gl_Position = uProj * uView * worldPos;
        }
    )";

    const char* kSceneFragmentShaderSrc = R"(
        #version 330 core
        in vec3 vFragPos;
        in vec3 vNormal;
        in vec3 vDiffuse;
        in vec3 vEmissive;

        uniform vec3 uViewPos;

        out vec4 FragColor;

        void main() {
            vec3 N = normalize(vNormal);
            if (!gl_FrontFacing) {
                N = -N;
            }

            vec3 V = normalize(uViewPos - vFragPos);
            vec3 L1 = normalize(vec3(0.35, 0.90, 0.45));
            vec3 L2 = normalize(vec3(-0.45, 0.55, -0.55));

            float diff1 = max(dot(N, L1), 0.0);
            float diff2 = max(dot(N, L2), 0.0) * 0.45;

            vec3 H1 = normalize(L1 + V);
            float spec = pow(max(dot(N, H1), 0.0), 48.0) * 0.35;

            vec3 ambient = vDiffuse * 0.36;
            vec3 lit = ambient + vDiffuse * (diff1 * 0.85 + diff2) + vec3(spec) * 0.45 + vEmissive;
            FragColor = vec4(lit, 1.0);
        }
    )";
}

/**
 * @brief Inicjalizuje scenę 3D, wczytując labirynt, animowanego Pac-Mana (korpus i szczęki) oraz duszki.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
MazeScene::MazeScene(const std::string& models_dir)
    : shader_(nullptr),
      pacman_dir_(0),
      queued_turn_(0),
      turn_left_was_pressed_(false),
      turn_right_was_pressed_(false),
      reverse_was_pressed_(false),
      pacman_x_(kPacmanStartX),
      pacman_z_(kPacmanStartZ),
      pacman_yaw_rad_(kDefaultCamYawRad),
      pacman_chomp_phase_(0.0f),
      elapsed_time_(0.0f),
      cam_yaw_rad_(kDefaultCamYawRad),
      cam_pitch_deg_(kDefaultCamPitchDeg),
      cam_distance_(kDefaultCamDistance),
      cam_follow_pacman_(true),
      maze_min_x_(1e9f),
      maze_max_x_(-1e9f),
      maze_min_z_(1e9f),
      maze_max_z_(-1e9f),
      first_mouse_(true),
      last_mouse_x_(0.0),
      last_mouse_y_(0.0) {
    shader_ = new Shader(kSceneVertexShaderSrc, kSceneFragmentShaderSrc);

    const std::string base = (!models_dir.empty() && (models_dir.back() == '/' || models_dir.back() == '\\'))
        ? models_dir
        : models_dir + "/";

    load_obj_mesh(base + "maze.obj", maze_mesh_, true);
    if (maze_min_x_ > maze_max_x_ || maze_min_z_ > maze_max_z_) {
        maze_min_x_ = -18.0f;
        maze_max_x_ = 18.0f;
        maze_min_z_ = -28.0f;
        maze_max_z_ = 28.0f;
    }
    load_pacman_meshes(base + "pacman.obj");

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
    add_wall_collider(-1.0f, -3.0f, 1.0f, -3.0f, 1.0f, -1.0f);
    add_wall_collider(-1.0f, -3.0f, 1.0f, -1.0f, -1.0f, -1.0f);
}

/**
 * @brief Zwalnia zasoby OpenGL (shader oraz siatki labiryntu, Pac-Mana i duszków).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
MazeScene::~MazeScene() {
    delete shader_;
    destroy_mesh(maze_mesh_);
    destroy_mesh(pacman_body_mesh_);
    destroy_mesh(pacman_upper_jaw_mesh_);
    destroy_mesh(pacman_lower_jaw_mesh_);
    for (auto& g : ghosts_) {
        destroy_mesh(g.mesh);
    }
}

void MazeScene::destroy_mesh(MeshGPU& mesh) const {
    if (mesh.vao != 0) {
        glDeleteVertexArrays(1, &mesh.vao);
        mesh.vao = 0;
    }
    if (mesh.vbo != 0) {
        glDeleteBuffers(1, &mesh.vbo);
        mesh.vbo = 0;
    }
    mesh.vertex_count = 0;
}

/**
 * @brief Wysyła tablicę wierzchołków do bufora GPU i konfiguruje atrybuty VAO/VBO.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::upload_mesh(const std::vector<Vertex>& vertices, MeshGPU& out_mesh) const {
    if (vertices.empty()) {
        return;
    }

    out_mesh.vertex_count = static_cast<int>(vertices.size());
    glGenVertexArrays(1, &out_mesh.vao);
    glGenBuffers(1, &out_mesh.vbo);

    glBindVertexArray(out_mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, out_mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    constexpr GLsizei stride = sizeof(Vertex);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(9 * sizeof(float)));
    glEnableVertexAttribArray(3);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

/**
 * @brief Parsuje plik OBJ wraz z materiałami MTL i przekazuje każdy trójkąt do funkcji zwrotnej.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
static bool parse_obj_triangles(
    const std::string& obj_path,
    const std::function<void(const std::string&, const Vec3&, const Vec3&, const Vec3&, const Vec3&, const MaterialColor&)>& on_triangle) {
    std::ifstream file(obj_path);
    if (!file) {
        std::cerr << "Nie udało się otworzyć modelu: " << obj_path << "\n";
        return false;
    }

    std::vector<Vec3> positions;
    std::unordered_map<std::string, MaterialColor> materials;
    MaterialColor active_mat;
    std::string active_object;

    std::string base_dir = directory_of(obj_path);
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string key;
        if (!(iss >> key)) {
            continue;
        }
        if (key == "mtllib") {
            std::string mtl_name;
            if (iss >> mtl_name) {
                materials = load_mtl(base_dir + mtl_name);
                if (materials.empty()) {
                    materials = load_mtl(fallback_mtl_path(obj_path));
                }
            }
        } else if (key == "o") {
            iss >> active_object;
        } else if (key == "usemtl") {
            std::string mat_name;
            if (iss >> mat_name) {
                auto it = materials.find(mat_name);
                if (it != materials.end()) {
                    active_mat = it->second;
                }
            }
        } else if (key == "v") {
            Vec3 p{};
            iss >> p.x >> p.y >> p.z;
            positions.push_back(p);
        } else if (key == "f") {
            std::vector<int> face_indices;
            std::string tok;
            while (iss >> tok) {
                face_indices.push_back(parse_obj_vertex_index(tok, static_cast<int>(positions.size())));
            }
            for (size_t i = 1; i + 1 < face_indices.size(); ++i) {
                const Vec3& p0 = positions[face_indices[0]];
                const Vec3& p1 = positions[face_indices[i]];
                const Vec3& p2 = positions[face_indices[i + 1]];
                Vec3 n = vec_normalize(vec_cross(vec_sub(p1, p0), vec_sub(p2, p0)));
                MaterialColor tri_mat = resolve_triangle_material(active_object, active_mat, p0, p1, p2, n);
                on_triangle(active_object, p0, p1, p2, n, tri_mat);
            }
        }
    }
    return true;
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
            maze_min_x_ = std::min({ maze_min_x_, p0.x, p1.x, p2.x });
            maze_max_x_ = std::max({ maze_max_x_, p0.x, p1.x, p2.x });
            maze_min_z_ = std::min({ maze_min_z_, p0.z, p1.z, p2.z });
            maze_max_z_ = std::max({ maze_max_z_, p0.z, p1.z, p2.z });

            if (p0.y > 6.0f && p1.y > 6.0f && p2.y > 6.0f) {
                add_wall_collider(p0.x, p0.z, p1.x, p1.z, p2.x, p2.z);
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
 * @brief Wczytuje model Pac-Mana z podziałem na korpus (OBSphere.002/003) oraz górną (OBSphere.004) i dolną szczękę (OBSphere.005).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool MazeScene::load_pacman_meshes(const std::string& obj_path) {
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

    upload_mesh(body_verts, pacman_body_mesh_);
    upload_mesh(upper_jaw_verts, pacman_upper_jaw_mesh_);
    upload_mesh(lower_jaw_verts, pacman_lower_jaw_mesh_);

    int total_tris = (pacman_body_mesh_.vertex_count + pacman_upper_jaw_mesh_.vertex_count + pacman_lower_jaw_mesh_.vertex_count) / 3;
    std::cout << "[SCENA] Wczytano animowanego Pac-Mana (" << total_tris << " trojkatow): " << obj_path << "\n";
    return total_tris > 0;
}

/**
 * @brief Dodaje trójkąt ściany labiryntu z obwiednią AABB do wektora kolizji.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::add_wall_collider(float ax, float az, float bx, float bz, float cx, float cz) {
    wall_colliders_.push_back({
        ax, az, bx, bz, cx, cz,
        std::min({ ax, bx, cx }), std::max({ ax, bx, cx }),
        std::min({ az, bz, cz }), std::max({ az, bz, cz })
    });
}

/**
 * @brief Sprawdza kolizję okręgu z granicami i ścianami labiryntu w płaszczyźnie XZ.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool MazeScene::collides_with_walls(float x, float z, float radius) const {
    if (x - radius < maze_min_x_ || x + radius > maze_max_x_ ||
        z - radius < maze_min_z_ || z + radius > maze_max_z_) {
        return true;
    }

    for (const auto& tri : wall_colliders_) {
        if (x + radius < tri.min_x || x - radius > tri.max_x ||
            z + radius < tri.min_z || z - radius > tri.max_z) {
            continue;
        }
        if (circle_intersects_triangle_2d(x, z, radius, tri.ax, tri.az, tri.bx, tri.bz, tri.cx, tri.cz)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Przesuwa Pac-Mana w zadanym kierunku bez ślizgania się po ścianach (zatrzymuje się na przeszkodzie).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool MazeScene::move_pacman_with_collisions(float step_x, float step_z) {
    if (!collides_with_walls(pacman_x_ + step_x, pacman_z_ + step_z, kPacmanRadius)) {
        pacman_x_ += step_x;
        pacman_z_ += step_z;
        return true;
    }

    // Dociągnięcie dokładnie do ściany bez ślizgania się w bok
    float lo = 0.0f;
    float hi = 1.0f;
    for (int i = 0; i < 4; ++i) {
        float mid = 0.5f * (lo + hi);
        if (!collides_with_walls(pacman_x_ + step_x * mid, pacman_z_ + step_z * mid, kPacmanRadius)) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    if (lo > 0.05f) {
        pacman_x_ += step_x * lo;
        pacman_z_ += step_z * lo;
    }
    return false;
}

/**
 * @brief Przywraca początkową pozycję Pac-Mana, fazę animacji szczęki oraz domyślne ustawienie kamery.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
/**
 * @brief Przywraca domyślne ustawienia kamery (takie jak po starcie gry) i przykleja ją za plecami Pac-Mana.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::reset_camera() {
    cam_yaw_rad_ = pacman_yaw_rad_;
    cam_pitch_deg_ = kDefaultCamPitchDeg;
    cam_distance_ = kDefaultCamDistance;
    cam_follow_pacman_ = true;
    first_mouse_ = true;
}

/**
 * @brief Przywraca początkową pozycję Pac-Mana, fazę animacji szczęki oraz domyślne ustawienie kamery.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::reset_scene() {
    pacman_dir_ = 0;
    queued_turn_ = 0;
    turn_left_was_pressed_ = false;
    turn_right_was_pressed_ = false;
    reverse_was_pressed_ = false;
    pacman_x_ = kPacmanStartX;
    pacman_z_ = kPacmanStartZ;
    pacman_yaw_rad_ = kDefaultCamYawRad;
    pacman_chomp_phase_ = 0.0f;
    reset_camera();
}

/**
 * @brief Aktualizuje ruch Pac-Mana 1:1 jak w oryginalnej grze 2D (4 kierunki, kolejkowanie skrętu 90°, brak ślizgania).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::update(float delta_time, GLFWwindow* window) {
    elapsed_time_ += delta_time;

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
        pacman_dir_ = (pacman_dir_ + 2) & 3;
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
        const int new_dir = (pacman_dir_ + queued_turn_ + 4) & 3;
        float new_fx = 0.0f;
        float new_fz = 0.0f;
        dir_vector(new_dir, new_fx, new_fz);

        float snap_x = pacman_x_;
        float snap_z = pacman_z_;
        if (pacman_dir_ == 0 || pacman_dir_ == 2) {
            if (std::abs(pacman_z_ - std::round(pacman_z_)) <= 0.45f) {
                snap_z = std::round(pacman_z_);
            }
        } else {
            if (std::abs(pacman_x_ - std::round(pacman_x_)) <= 0.45f) {
                snap_x = std::round(pacman_x_);
            }
        }

        if (!collides_with_walls(snap_x, snap_z, kPacmanRadius) &&
            !collides_with_walls(snap_x + new_fx * 0.35f, snap_z + new_fz * 0.35f, kPacmanRadius)) {
            pacman_x_ = snap_x;
            pacman_z_ = snap_z;
            pacman_dir_ = new_dir;
            queued_turn_ = 0;
        }
    }

    pacman_yaw_rad_ = static_cast<float>(pacman_dir_) * (kPi * 0.5f);
    if (cam_follow_pacman_) {
        float diff = pacman_yaw_rad_ - cam_yaw_rad_;
        while (diff > kPi) diff -= 2.0f * kPi;
        while (diff < -kPi) diff += 2.0f * kPi;
        const float blend = std::min(1.0f, delta_time * 10.0f);
        cam_yaw_rad_ += diff * blend;
    }

    // Pac-Man automatycznie porusza się do przodu i zatrzymuje na ścianie
    float fwd_x = 0.0f;
    float fwd_z = 0.0f;
    dir_vector(pacman_dir_, fwd_x, fwd_z);
    const float step_x = fwd_x * kPacmanSpeed * delta_time;
    const float step_z = fwd_z * kPacmanSpeed * delta_time;
    const bool is_moving = move_pacman_with_collisions(step_x, step_z);

    const float chomp_speed = is_moving ? kPacmanMoveChompSpeed : kPacmanIdleChompSpeed;
    pacman_chomp_phase_ += delta_time * chomp_speed;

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
        cam_follow_pacman_ = false;
    }
    if (!cam_follow_pacman_) {
        cam_yaw_rad_ -= static_cast<float>(dx) * 0.004f;
        cam_pitch_deg_ = std::max(5.0f, std::min(75.0f, cam_pitch_deg_ + static_cast<float>(dy) * 0.18f));
    }
}

/**
 * @brief Przybliża i oddala kamerę kółkiem myszy w zakresie [kMinCamDistance, kMaxCamDistance].
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void MazeScene::on_scroll(double yoffset) {
    cam_distance_ = std::max(kMinCamDistance, std::min(kMaxCamDistance, cam_distance_ - static_cast<float>(yoffset) * 0.8f));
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

    // Docelowa pozycja kamery za plecami Pac-Mana (wewnątrz korytarza labiryntu)
    float pitch = cam_pitch_deg_ * kPi / 180.0f;
    float horiz_dist = cam_distance_ * std::cos(pitch);
    float vert_offset = cam_distance_ * std::sin(pitch);

    float fwd_x = std::sin(cam_yaw_rad_);
    float fwd_z = std::cos(cam_yaw_rad_);

    float desired_eye_x = pacman_x_ - fwd_x * horiz_dist;
    float desired_eye_z = pacman_z_ - fwd_z * horiz_dist;
    float desired_eye_y = (kFloorY + 0.65f) + vert_offset;

    // Gdy kamera znajduje się ponad ścianami labiryntu, nie koliduje z nimi; w korytarzach działa spring-arm
    float safe_t = 1.0f;
    if (desired_eye_y <= kMazeTopY) {
        safe_t = 0.0f;
        constexpr int kRaySteps = 24;
        for (int i = 1; i <= kRaySteps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(kRaySteps);
            float test_x = pacman_x_ + (desired_eye_x - pacman_x_) * t;
            float test_z = pacman_z_ + (desired_eye_z - pacman_z_) * t;
            if (collides_with_walls(test_x, test_z, 0.22f)) {
                break;
            }
            safe_t = t;
        }
        safe_t = std::max(0.22f, safe_t);
    }

    float eye_x = pacman_x_ + (desired_eye_x - pacman_x_) * safe_t;
    float eye_z = pacman_z_ + (desired_eye_z - pacman_z_) * safe_t;
    // Gdy ściana wymusi przybliżenie kamery w korytarzu, lekko unosimy ją ponad Pac-Mana
    float eye_y = (kFloorY + 0.65f) + vert_offset * safe_t + (1.0f - safe_t) * 0.75f;

    Vec3 eye{ eye_x, eye_y, eye_z };
    // Punkt obserwacji wysunięty przed Pac-Mana, aby było widać więcej pola przed nim
    Vec3 target{
        pacman_x_ + fwd_x * kCamLookAheadDistance,
        kFloorY + 0.85f,
        pacman_z_ + fwd_z * kCamLookAheadDistance
    };
    Vec3 up{ 0.0f, 1.0f, 0.0f };

    float view[16];
    float proj[16];
    float model[16];
    make_look_at(eye, target, up, view);
    float aspect = static_cast<float>(window_width) / static_cast<float>(window_height);
    make_perspective(60.0f * kPi / 180.0f, aspect, 0.1f, 300.0f, proj);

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
    const float mouth_open_rad = 0.5f * (1.0f - std::cos(pacman_chomp_phase_)) * kPacmanMaxMouthAngleRad;
    if (pacman_body_mesh_.vao != 0) {
        make_transform_y(pacman_x_, kFloorY, pacman_z_, pacman_yaw_rad_, model, kPacmanScale);
        shader_->set_mat4("uModel", model);
        glBindVertexArray(pacman_body_mesh_.vao);
        glDrawArrays(GL_TRIANGLES, 0, pacman_body_mesh_.vertex_count);
    }
    if (pacman_upper_jaw_mesh_.vao != 0) {
        make_pacman_jaw_transform(pacman_x_, kFloorY, pacman_z_, pacman_yaw_rad_, kPacmanScale, kPacmanJawHingeY, -mouth_open_rad, model);
        shader_->set_mat4("uModel", model);
        glBindVertexArray(pacman_upper_jaw_mesh_.vao);
        glDrawArrays(GL_TRIANGLES, 0, pacman_upper_jaw_mesh_.vertex_count);
    }
    if (pacman_lower_jaw_mesh_.vao != 0) {
        make_pacman_jaw_transform(pacman_x_, kFloorY, pacman_z_, pacman_yaw_rad_, kPacmanScale, kPacmanJawHingeY, mouth_open_rad, model);
        shader_->set_mat4("uModel", model);
        glBindVertexArray(pacman_lower_jaw_mesh_.vao);
        glDrawArrays(GL_TRIANGLES, 0, pacman_lower_jaw_mesh_.vertex_count);
    }

    // 3. Duszki w początkowej zagrodzie w środku labiryntu
    for (const auto& g : ghosts_) {
        if (g.mesh.vao != 0) {
            float bob = (std::sin(elapsed_time_ * 3.0f + g.phase) + 1.0f) * 0.04f;
            make_transform_y(g.x, kFloorY + bob, g.z, 0.0f, model);
            shader_->set_mat4("uModel", model);
            glBindVertexArray(g.mesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, g.mesh.vertex_count);
        }
    }

    glBindVertexArray(0);
    glDisable(GL_DEPTH_TEST);
}
