#pragma once

#include <cstdint>
#include <string>

#include "raylib.h"
#include "texture.h"
#include "ui/ui.h"

namespace ui {

class Icon;

// Where the tooltip's top-left corner goes relative to the thing being hovered
enum class TooltipPlacement {
    LeftBottom, // At the target's bottom-left corner, m_gap below it
    RightTop, // At the target's top-right corner, m_gap to the right of it
    LeftTop,
};

class Tooltip {
private:
    static constexpr float PADDING_X = 18.0f;
    static constexpr float PADDING_Y = 14.0f;
    static constexpr float SECTION_GAP = 6.0f; // Space between the header and the description

public:
    std::string m_header;
    std::string m_description;

    mutable TextLayout m_header_layout;
    mutable TextLayout m_description_layout;

    TooltipPlacement m_placement = TooltipPlacement::LeftBottom;
    float m_gap = 8.0f;

    std::string m_font = "main";
    int32_t m_header_font_size = 24;
    int32_t m_description_font_size = 18;
    float m_max_width = 360.0f; // Text wraps at this width
    float m_line_spacing = 1.1f; // Line height as a multiple of the font size

    Color m_header_color = WHITE;
    Color m_description_color = WHITE;

    mutable TextureInstance m_background;

public:
    Tooltip(const std::string& header, const std::string& description);

    Vector2 measure() const;
    void render(const Rectangle& target) const;
    void render(const Icon& icon) const;

    Tooltip& set_placement(TooltipPlacement placement) {
        m_placement = placement;
        return *this;
    }
};

void render_tooltip_list(
    const std::vector<Tooltip>& tooltips,
    const Rectangle& target,
    TooltipPlacement placement,
    float spacing = 6.0f
);

} // namespace ui
