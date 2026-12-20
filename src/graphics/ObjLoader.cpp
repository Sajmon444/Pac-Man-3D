/**
 * @file ObjLoader.cpp
 * @brief Implementacja parsera plików OBJ i MTL.
 */

#include "graphics/ObjLoader.h"
#include "game/SceneConstants.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace {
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
}

bool parse_obj_triangles(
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
