/**
 * @file MazeCollider.h
 * @brief Detekcja kolizji 2D okręgów ze ścianami i granicami labiryntu w płaszczyźnie XZ.
 */

#ifndef MAZE_COLLIDER_H
#define MAZE_COLLIDER_H

#include <vector>

struct WallTriangle2D {
    float ax, az;
    float bx, bz;
    float cx, cz;
    float min_x, max_x;
    float min_z, max_z;
};

/**
 * @class MazeCollider
 * @brief Przechowuje trójkąty ścian labiryntu i sprawdza kolizje okręgu w płaszczyźnie XZ.
 */
class MazeCollider {
public:
    MazeCollider();

    void expand_bounds(float x, float z);
    void finalize_bounds_if_empty();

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

private:
    std::vector<WallTriangle2D> wall_colliders_;
    float maze_min_x_; ///< Minimalna współrzędna X labiryntu.
    float maze_max_x_; ///< Maksymalna współrzędna X labiryntu.
    float maze_min_z_; ///< Minimalna współrzędna Z labiryntu.
    float maze_max_z_; ///< Maksymalna współrzędna Z labiryntu.
};

#endif // MAZE_COLLIDER_H
