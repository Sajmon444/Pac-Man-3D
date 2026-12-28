/**
 * @file Shader.cpp
 * @brief Implementacja metod klasy Shader.
 * @date 2026-11-23
 * @author Szymon Pawełczyk (39101)
 */

#include "Shader.h"
#include <iostream>

Shader::Shader(const char* vertex_src, const char* fragment_src) {
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertex_src, nullptr);
    glCompileShader(vertex);
    check_compile_errors(vertex, "VERTEX");

    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragment_src, nullptr);
    glCompileShader(fragment);
    check_compile_errors(fragment, "FRAGMENT");

    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    check_compile_errors(ID, "PROGRAM");

    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

Shader::~Shader() {
    glDeleteProgram(ID);
}

void Shader::use() const {
    glUseProgram(ID);
}

void Shader::set_vec3(const std::string& name, float r, float g, float b) const {
    glUniform3f(glGetUniformLocation(ID, name.c_str()), r, g, b);
}

void Shader::set_vec2(const std::string& name, float x, float y) const {
    glUniform2f(glGetUniformLocation(ID, name.c_str()), x, y);
}

void Shader::set_mat4(const std::string& name, const float* matrix) const {
    glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, matrix);
}

void Shader::check_compile_errors(unsigned int shader, const std::string& type) const {
    int success = 0;
    char info_log[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, nullptr, info_log);
            std::cerr << "Błąd kompilacji shadera (" << type << "):\n" << info_log << "\n";
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, nullptr, info_log);
            std::cerr << "Błąd linkowania programu shaderów:\n" << info_log << "\n";
        }
    }
}