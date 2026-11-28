#pragma once

#include <string>

#include "texture.h"

namespace ui {

class Icon {
public:
    TextureInstance m_texture;
    std::string m_text;

    bool m_is_clickable = false;
    bool m_is_hovered = false;
    bool m_was_clicked = false;
    bool m_is_pressed = false;
    bool m_is_enabled = true;

    Vector2 m_text_offset = {0.0f, 0.0f};
    Color m_text_color = WHITE;
    Color m_outline_color = BLACK;
    float m_outline_width = 1.5f;
    int32_t m_font_size = 24;
    std::string m_font = "main";
    float m_hover_scale = 1.15f;

public:
    Icon() = default;

    Icon& set_texture(const std::string& texture_name);
    Icon& set_position(Vector2 center);
    Icon& set_size(Vector2 size);
    Icon& set_text(const std::string& text);

    bool contains_point(Vector2 point) const;

    void update(bool accepts_input);
    void render() const;

    void reset_state() {
        m_is_hovered = false;
        m_was_clicked = false;
        m_is_pressed = false;
    }
};

} // namespace ui