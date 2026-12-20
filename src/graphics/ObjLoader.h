/**
 * @file ObjLoader.h
 * @brief Parser plików Wavefront OBJ oraz materiałów MTL.
 */

#ifndef OBJ_LOADER_H
#define OBJ_LOADER_H

#include "math/Math3D.h"
#include <functional>
#include <string>

struct MaterialColor {
    float dr = 0.2f, dg = 0.2f, db = 0.2f;
    float er = 0.0f, eg = 0.0f, eb = 0.0f;
};

/**
 * @brief Parsuje plik OBJ wraz z materiałami MTL i przekazuje każdy trójkąt do funkcji zwrotnej.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
bool parse_obj_triangles(
    const std::string& obj_path,
    const std::function<void(const std::string&, const Vec3&, const Vec3&, const Vec3&, const Vec3&, const MaterialColor&)>& on_triangle);

#endif // OBJ_LOADER_H
