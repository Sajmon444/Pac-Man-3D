/**
 * @file Ghost.h
 * @brief Reprezentacja duszków w środkowej zagrodzie labiryntu.
 */

#ifndef GHOST_H
#define GHOST_H

#include "graphics/Mesh.h"

class Shader;

struct GhostActor {
    MeshGPU mesh;
    float x = 0.0f;
    float z = 0.0f;
    float phase = 0.0f;
};

/**
 * @brief Renderuje pojedynczego duszka z animacją unoszenia.
 */
void render_ghost(const GhostActor& ghost, float elapsed_time, const Shader& shader);

#endif // GHOST_H
