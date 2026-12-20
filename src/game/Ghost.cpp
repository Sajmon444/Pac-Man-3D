/**
 * @file Ghost.cpp
 * @brief Implementacja renderowania duszków.
 */

#include "game/Ghost.h"
#include "game/SceneConstants.h"
#include "graphics/Shader.h"
#include "math/Math3D.h"
#include <glad/glad.h>
#include <cmath>

void render_ghost(const GhostActor& ghost, float elapsed_time, const Shader& shader) {
    if (ghost.mesh.vao != 0) {
        float model[16];
        float bob = (std::sin(elapsed_time * 3.0f + ghost.phase) + 1.0f) * 0.04f;
        make_transform_y(ghost.x, kFloorY + bob, ghost.z, 0.0f, model);
        shader.set_mat4("uModel", model);
        glBindVertexArray(ghost.mesh.vao);
        glDrawArrays(GL_TRIANGLES, 0, ghost.mesh.vertex_count);
    }
}
