#pragma once

#include <cstdint>
#include <string>

#include "raylib.h"
#include "texture.h"

namespace ui {

// Is the position the center? Top left corner?
enum class Anchor { TopLeft, Center };

struct TextLayout {
    std::vector<std::string> lines;
    int32_t font_size = 0;
};

// Just a wrapper around a texture.
class Icon {
public:
    TextureInstance m_texture;

public:
    Icon(const std::string& texture_name);

    void render() const;
};

class Tooltip {
public:
    std::string m_heading;
    std::string m_body;
};

Vector2 center_from_top_left(Vector2 top_left, Vector2 size);

void rectangle(Vector2 position, Vector2 size, Color color, Anchor anchor = Anchor::Center);

void text(
    const std::string& font_name,
    const char* text,
    Vector2 position,
    int32_t font_size,
    Color text_color,
    Anchor anchor = Anchor::Center
);

void text_outlined(
    const std::string& font_name,
    const char* text,
    Vector2 position,
    int32_t font_size,
    Color text_color,
    float outline_width,
    Color outline_color,
    Anchor anchor = Anchor::Center
);

int32_t fit_font_size(
    const std::string& font_name,
    const std::string& text,
    float max_width,
    int32_t max_font_size
);

TextLayout fit_text(
    const std::string& font_name,
    const std::string& text,
    Vector2 box,
    int32_t max_font_size,
    int32_t min_font_size,
    float line_spacing
);

void text_block(
    const std::string& font_name,
    const std::vector<std::string>& lines,
    Vector2 center,
    int32_t font_size,
    float line_spacing,
    Color text_color
);

} // namespace ui