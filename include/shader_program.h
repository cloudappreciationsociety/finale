#pragma once

#include <string>

#include "raylib.h"

class ShaderProgram {
private:
    Shader m_shader;
    bool m_is_loaded;

public:
    static constexpr int NOT_LOADED = -1;

    ShaderProgram();
    ~ShaderProgram();

    // Loads a vertex + fragment shader pair
    bool load(const std::string& vertex_path, const std::string& fragment_path);
    // Unload shader
    void unload();

    // Begins and ends use of the shader
    void begin();
    void end();

    // Set uniform by name
    void set_vector2(const std::string& name, Vector2 value);
    void set_float(const std::string& name, float value);
    void set_int(const std::string& name, int value);

    // Getters
    Shader& get_shader() {
        return m_shader;
    }

    bool is_loaded() const {
        return m_is_loaded;
    }
};