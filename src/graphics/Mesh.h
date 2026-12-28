/**
 * @file Mesh.h
 * @brief Struktury wierzchołków i siatek GPU (VAO/VBO) oraz funkcje pomocnicze OpenGL.
 */

#ifndef MESH_H
#define MESH_H

#include <vector>

struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float dr, dg, db;
    float er, eg, eb;
};

struct MeshGPU {
    unsigned int vao = 0;
    unsigned int vbo = 0;
    int vertex_count = 0;
};

/**
 * @brief Wysyła tablicę wierzchołków do bufora GPU i konfiguruje atrybuty VAO/VBO.
 * @param vertices Wektor wierzchołków trójkątów.
 * @param out_mesh Docelowa struktura VAO/VBO.
 * @author Szymon Pawełczyk (39101)
 * @date 2026-12-20
 */
void upload_mesh(const std::vector<Vertex>& vertices, MeshGPU& out_mesh);

/**
 * @brief Zwalnia bufory VAO/VBO siatki na GPU.
 */
void destroy_mesh(MeshGPU& mesh);

#endif // MESH_H
