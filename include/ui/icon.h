#pragma once

#include <string>

#include "texture.h"

namespace ui {

// A texture with optional centered text
class Icon {
public:
    TextureInstance m_texture;
    std::string m_text;

    bool m_is_enabled = true; // Disabled icons are drawn faded, and ui::button() ignores them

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
    Icon& set_scale(float scale);
    Icon& set_text(const std::string& text);

    bool contains_point(Vector2 point) const;
    Rectangle get_bounds() const;

    // Hovered: drawn enlarged; pressed: drawn darker
    void render(bool hovered = false, bool pressed = false) const;
};

} // namespace ui
