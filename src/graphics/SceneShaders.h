/**
 * @file SceneShaders.h
 * @brief Kody źródłowe shaderów OpenGL dla sceny 3D.
 */

#ifndef SCENE_SHADERS_H
#define SCENE_SHADERS_H

inline const char* kSceneVertexShaderSrc = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aNormal;
    layout (location = 2) in vec3 aDiffuse;
    layout (location = 3) in vec3 aEmissive;

    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProj;

    out vec3 vFragPos;
    out vec3 vNormal;
    out vec3 vDiffuse;
    out vec3 vEmissive;

    void main() {
        vec4 worldPos = uModel * vec4(aPos, 1.0);
        vFragPos = worldPos.xyz;
        vNormal = mat3(uModel) * aNormal;
        vDiffuse = aDiffuse;
        vEmissive = aEmissive;
        gl_Position = uProj * uView * worldPos;
    }
)";

inline const char* kSceneFragmentShaderSrc = R"(
    #version 330 core
    in vec3 vFragPos;
    in vec3 vNormal;
    in vec3 vDiffuse;
    in vec3 vEmissive;

    uniform vec3 uViewPos;

    out vec4 FragColor;

    void main() {
        vec3 N = normalize(vNormal);
        if (!gl_FrontFacing) {
            N = -N;
        }

        vec3 V = normalize(uViewPos - vFragPos);
        vec3 L1 = normalize(vec3(0.35, 0.90, 0.45));
        vec3 L2 = normalize(vec3(-0.45, 0.55, -0.55));

        float diff1 = max(dot(N, L1), 0.0);
        float diff2 = max(dot(N, L2), 0.0) * 0.45;

        vec3 H1 = normalize(L1 + V);
        float spec = pow(max(dot(N, H1), 0.0), 48.0) * 0.35;

        vec3 ambient = vDiffuse * 0.36;
        vec3 lit = ambient + vDiffuse * (diff1 * 0.85 + diff2) + vec3(spec) * 0.45 + vEmissive;
        FragColor = vec4(lit, 1.0);
    }
)";

#endif // SCENE_SHADERS_H
