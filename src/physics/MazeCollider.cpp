/**
 * @file MazeCollider.cpp
 * @brief Implementacja detekcji kolizji 2D ze ścianami labiryntu.
 */

#include "physics/MazeCollider.h"
#include <algorithm>

namespace {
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
}

MazeCollider::MazeCollider()
    : maze_min_x_(1e9f),
      maze_max_x_(-1e9f),
      maze_min_z_(1e9f),
      maze_max_z_(-1e9f) {
}

void MazeCollider::expand_bounds(float x, float z) {
    maze_min_x_ = std::min(maze_min_x_, x);
    maze_max_x_ = std::max(maze_max_x_, x);
    maze_min_z_ = std::min(maze_min_z_, z);
    maze_max_z_ = std::max(maze_max_z_, z);
}

void MazeCollider::finalize_bounds_if_empty() {
    if (maze_min_x_ > maze_max_x_ || maze_min_z_ > maze_max_z_) {
        maze_min_x_ = -18.0f;
        maze_max_x_ = 18.0f;
        maze_min_z_ = -28.0f;
        maze_max_z_ = 28.0f;
    }
}

void MazeCollider::add_wall_collider(float ax, float az, float bx, float bz, float cx, float cz) {
    wall_colliders_.push_back({
        ax, az, bx, bz, cx, cz,
        std::min({ ax, bx, cx }), std::max({ ax, bx, cx }),
        std::min({ az, bz, cz }), std::max({ az, bz, cz })
    });
}

bool MazeCollider::collides_with_walls(float x, float z, float radius) const {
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
