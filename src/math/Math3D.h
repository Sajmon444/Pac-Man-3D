/**
 * @file Math3D.h
 * @brief Narzędzia matematyczne 3D: wektory oraz macierze transformacji i projekcji 4x4 w układzie kolumnowym.
 */

#ifndef MATH_3D_H
#define MATH_3D_H

constexpr float kPi = 3.14159265358979323846f;

struct Vec3 {
    float x, y, z;
};

Vec3 vec_sub(const Vec3& a, const Vec3& b);
Vec3 vec_cross(const Vec3& a, const Vec3& b);
float vec_dot(const Vec3& a, const Vec3& b);
Vec3 vec_normalize(const Vec3& v);

void make_identity(float* out);

/**
 * @brief Buduje macierz transformacji z przesunięciem, obrotem wokół osi Y oraz jednolitą skalą.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void make_transform_y(float tx, float ty, float tz, float yaw_rad, float* out, float scale = 1.0f);

/**
 * @brief Mnoży dwie macierze 4x4 w układzie kolumnowym (out = a * b).
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void mat4_mul(const float* a, const float* b, float* out);

/**
 * @brief Buduje macierz translacji 4x4.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void make_translation(float tx, float ty, float tz, float* out);

/**
 * @brief Buduje macierz obrotu wokół osi X.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void make_rotation_x(float angle_rad, float* out);

void make_perspective(float fov_rad, float aspect, float z_near, float z_far, float* out);
void make_look_at(const Vec3& eye, const Vec3& target, const Vec3& up, float* out);

#endif // MATH_3D_H
