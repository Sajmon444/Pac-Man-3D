/**
 * @file Mesh.cpp
 * @brief Implementacja zarządzania siatkami GPU (VAO/VBO).
 */

#include "graphics/Mesh.h"
#include <glad/glad.h>

void destroy_mesh(MeshGPU& mesh) {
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

void upload_mesh(const std::vector<Vertex>& vertices, MeshGPU& out_mesh) {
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
