#include "shader_program.h"

#include <iostream>

ShaderProgram::ShaderProgram() : m_is_loaded(false) {
    m_shader = {0};
}

ShaderProgram::~ShaderProgram() {
    unload();
}

bool ShaderProgram::load(const std::string& vertex_path, const std::string& fragment_path) {
    unload(); // unload any previous shader

    m_shader = LoadShader(vertex_path.c_str(), fragment_path.c_str());

    if (m_shader.id == 0) {
        std::cerr << "Failed to load shader: " << vertex_path.c_str() << ", "
                  << fragment_path.c_str() << '\n';
        m_is_loaded = false;
        return false;
    }

    std::cout << "Successfully loaded shader: " << vertex_path.c_str() << ", "
              << fragment_path.c_str() << '\n';

    m_is_loaded = true;
    return true;
}

void ShaderProgram::begin() {
    if (m_is_loaded) {
        BeginShaderMode(m_shader);
    }
}

void ShaderProgram::end() {
    if (m_is_loaded) {
        EndShaderMode();
    }
}

void ShaderProgram::set_vector2(const std::string& name, Vector2 value) {
    if (!m_is_loaded) {
        return;
    }

    int location_id = GetShaderLocation(m_shader, name.c_str());
    if (location_id != NOT_LOADED) {
        SetShaderValue(m_shader, location_id, &value, SHADER_UNIFORM_VEC2);
    }
}

void ShaderProgram::set_float(const std::string& name, float value) {
    if (!m_is_loaded) {
        return;
    }

    int location_id = GetShaderLocation(m_shader, name.c_str());
    if (location_id != NOT_LOADED) {
        SetShaderValue(m_shader, location_id, &value, SHADER_UNIFORM_FLOAT);
    }
}

void ShaderProgram::set_int(const std::string& name, int value) {
    if (!m_is_loaded) {
        return;
    }

    int location_id = GetShaderLocation(m_shader, name.c_str());
    if (location_id != NOT_LOADED) {
        SetShaderValue(m_shader, location_id, &value, SHADER_UNIFORM_INT);
    }
}

void ShaderProgram::unload() {
    if (m_is_loaded) {
        UnloadShader(m_shader);
        m_shader = {0};
        m_is_loaded = false;
    }
}