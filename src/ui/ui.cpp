#include "ui/ui.h"

#include <sstream>
#include <unordered_map>

#include "asset_manager.h"

static constexpr float TEXT_SPACING = 0.05f;

static std::unordered_map<ui::Anchor, Vector2> ANCHOR_MULTIPLIERS = {
    {ui::Anchor::TopLeft, {0.0f, 0.0f}},
    {ui::Anchor::CenterLeft, {0.0f, -0.5f}},
    {ui::Anchor::Center, {-0.5f, -0.5f}}
};

static Vector2 measure_text(const Font& font, const char* text, float size) {
    return MeasureTextEx(font, text, size, size * TEXT_SPACING);
}

namespace ui {

Vector2 center_from_top_left(Vector2 top_left, Vector2 size) {
    return {top_left.x + size.x / 2.0f, top_left.y + size.y / 2.0f};
}

void rectangle(Vector2 position, Vector2 size, Color color, Anchor anchor) {
    DrawRectangle(
        position.x + size.x * ANCHOR_MULTIPLIERS[anchor].x,
        position.y + size.y * ANCHOR_MULTIPLIERS[anchor].y,
        size.x,
        size.y,
        color
    );
}

Vector2 text_size(const std::string& font_name, const char* text, int32_t font_size) {
    Font font = AssetManager::get().get_font(font_name);
    return measure_text(font, text, font_size);
}

Vector2 text(
    const std::string& font_name,
    const char* text,
    Vector2 position,
    int32_t font_size,
    Color text_color,
    Anchor anchor
) {
    Font font = AssetManager::get().get_font(font_name);
    Vector2 text_bounds = measure_text(font, text, font_size);

    DrawTextEx(
        font,
        text,
        {position.x + text_bounds.x * ANCHOR_MULTIPLIERS[anchor].x,
         position.y + text_bounds.y * ANCHOR_MULTIPLIERS[anchor].y},
        font_size,
        font_size * TEXT_SPACING,
        text_color
    );

    return text_bounds;
}

Vector2 text_outlined(
    const std::string& font_name,
    const char* text,
    Vector2 position,
    int32_t font_size,
    Color text_color,
    float outline_width,
    Color outline_color,
    Anchor anchor
) {
    static constexpr int32_t DRAW_COUNT = 4;
    static constexpr int32_t SIGNS[DRAW_COUNT][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};

    Vector2 bounds = {0.0f, 0.0f};

    for (int32_t i = 0; i < DRAW_COUNT; ++i) {
        Vector2 draw_bounds = ui::text(
            font_name,
            text,
            {position.x + (SIGNS[i][0] * outline_width),
             position.y + (SIGNS[i][1] * outline_width)},
            font_size,
            outline_color,
            anchor
        );

        bounds.x = std::max(bounds.x, draw_bounds.x);
        bounds.y = std::max(bounds.y, draw_bounds.y);
    }

    ui::text(font_name, text, position, font_size, text_color, anchor);

    return bounds;
}

// Greedy word wrap
static std::vector<std::string> wrap_text(
    const std::string& font_name,
    const std::string& text,
    int32_t font_size,
    float max_width
) {
    Font font = AssetManager::get().get_font(font_name);

    std::vector<std::string> lines;

    // Read each line (delimited by \n)
    std::istringstream stream(text);
    std::string raw_line;

    while (std::getline(stream, raw_line)) {
        std::istringstream words(raw_line);
        std::string word;
        std::string line;

        while (words >> word) {
            std::string candidate = line.empty() ? word : line + " " + word;

            // If our current line will exceed max_width, finalize it and start a new line
            if (!line.empty() && measure_text(font, candidate.c_str(), font_size).x > max_width) {
                lines.push_back(line);
                line = word;
            } else {
                line = candidate;
            }
        }

        lines.push_back(line);
    }

    return lines;
}

int32_t fit_font_size(
    const std::string& font_name,
    const std::string& text,
    float max_width,
    int32_t max_font_size
) {
    Font font = AssetManager::get().get_font(font_name);

    float width = measure_text(font, text.c_str(), max_font_size).x;
    if (width <= max_width) {
        return max_font_size;
    }

    return std::max(1, static_cast<int32_t>(max_font_size * max_width / width));
}

// Wraps `text` into `box`, shrinking font size from `max_font_size` to `min_font_size` until everything fits
TextLayout fit_text(
    const std::string& font_name,
    const std::string& text,
    Vector2 box,
    int32_t max_font_size,
    int32_t min_font_size,
    float line_spacing
) {
    TextLayout layout;
    layout.font_size = max_font_size;
    layout.lines = wrap_text(font_name, text, layout.font_size, box.x);

    while (layout.font_size > min_font_size
           && layout.lines.size() * layout.font_size * line_spacing > box.y) {
        --layout.font_size;
        layout.lines = wrap_text(font_name, text, layout.font_size, box.x);
    }

    for (const std::string& line : layout.lines) {
        layout.width =
            std::max(layout.width, text_size(font_name, line.c_str(), layout.font_size).x);
    }
    layout.height = static_cast<float>(layout.lines.size()) * layout.font_size * line_spacing;

    return layout;
}

// Draws lines in a block (centered horizontally)
void text_block(
    const std::string& font_name,
    const std::vector<std::string>& lines,
    Vector2 center,
    int32_t font_size,
    float line_spacing,
    Color text_color
) {
    float line_height = font_size * line_spacing;
    float block_height = lines.size() * line_height;
    float y = center.y - block_height / 2.0f + line_height / 2.0f;

    for (const std::string& line : lines) {
        ui::text(font_name, line.c_str(), {center.x, y}, font_size, text_color, Anchor::Center);
        y += line_height;
    }
}

} // namespace ui