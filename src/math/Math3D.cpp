/**
 * @file Math3D.cpp
 * @brief Implementacja narzędzi matematycznych 3D.
 */

#include "math/Math3D.h"
#include <algorithm>
#include <cmath>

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

void make_transform_y(float tx, float ty, float tz, float yaw_rad, float* out, float scale) {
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

void make_translation(float tx, float ty, float tz, float* out) {
    make_identity(out);
    out[12] = tx;
    out[13] = ty;
    out[14] = tz;
}

void make_rotation_x(float angle_rad, float* out) {
    make_identity(out);
    float c = std::cos(angle_rad);
    float s = std::sin(angle_rad);
    out[5] = c;
    out[6] = s;
    out[9] = -s;
    out[10] = c;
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
