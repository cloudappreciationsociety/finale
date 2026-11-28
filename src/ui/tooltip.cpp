#include "ui/tooltip.h"

#include <algorithm>

#include "asset_manager.h"
#include "constants.h"
#include "ui/icon.h"
#include "ui/ui.h"

namespace ui {

struct Block {
    TextLayout layout;
    float width = 0.0f;
    float height = 0.0f;
};

Block make_block(
    const std::string& font,
    const std::string& text,
    int32_t font_size,
    float max_width,
    float line_spacing
) {
    Block block;

    // Infinite height so text never shrinks
    block.layout = fit_text(font, text, {max_width, 123456.0f}, font_size, font_size, line_spacing);

    for (const std::string& line : block.layout.lines) {
        block.width = std::max(block.width, text_size(font, line.c_str(), font_size).x);
    }
    block.height = static_cast<float>(block.layout.lines.size()) * font_size * line_spacing;

    return block;
}

void draw_block(
    const std::string& font,
    const Block& block,
    Vector2 top_left,
    float line_spacing,
    Color color
) {
    const float line_height = block.layout.font_size * line_spacing;

    for (size_t i = 0; i < block.layout.lines.size(); ++i) {
        ui::text_outlined(
            font,
            block.layout.lines[i].c_str(),
            {top_left.x, top_left.y + static_cast<float>(i) * line_height},
            block.layout.font_size,
            color,
            1.0f,
            BLACK,
            Anchor::TopLeft
        );
    }
}

Tooltip::Tooltip(const std::string& header, const std::string& description) :
    m_header(header),
    m_description(description) {
    m_background.load_asset(AssetManager::get().get_texture("ui_generic_bg"));
}

void Tooltip::render(const Rectangle& target) const {
    static constexpr float PADDING_X = 18.0f;
    static constexpr float PADDING_Y = 14.0f;
    static constexpr float SECTION_GAP = 6.0f; // Space between the header and the description
    static constexpr float SCREEN_MARGIN = 6.0f; // Never gets closer to the screen edge than this

    const Block header = make_block(m_font, m_header, m_header_size, m_max_width, m_line_spacing);
    const Block description =
        make_block(m_font, m_description, m_description_size, m_max_width, m_line_spacing);

    Rectangle panel = {
        0.0f,
        0.0f,
        std::max(header.width, description.width) + PADDING_X * 2.0f,
        header.height + SECTION_GAP + description.height + PADDING_Y * 2.0f
    };

    switch (m_placement) {
        case (TooltipPlacement::LeftBottom): {
            panel.x = target.x;
            panel.y = target.y + target.height + m_gap;
            break;
        }

        case (TooltipPlacement::RightTop): {
            panel.x = target.x + target.width + m_gap;
            panel.y = target.y;
            break;
        }

        case (TooltipPlacement::LeftTop): {
            panel.x = target.x - panel.width - m_gap;
            panel.y = target.y;
            break;
        }
    }

    // Keep it on screen
    const float max_x = constants::SCREEN_SIZE.x - panel.width - SCREEN_MARGIN;
    const float max_y = constants::SCREEN_SIZE.y - panel.height - SCREEN_MARGIN;
    panel.x = std::max(SCREEN_MARGIN, std::min(panel.x, max_x));
    panel.y = std::max(SCREEN_MARGIN, std::min(panel.y, max_y));

    m_background.m_position = {panel.x + panel.width * 0.5f, panel.y + panel.height * 0.5f};
    m_background.m_size = {panel.width, panel.height};
    m_background.render();

    Vector2 cursor = {panel.x + PADDING_X, panel.y + PADDING_Y};
    draw_block(m_font, header, cursor, m_line_spacing, m_header_color);
    cursor.y += header.height + SECTION_GAP;
    draw_block(m_font, description, cursor, m_line_spacing, m_description_color);
}

void Tooltip::render(const Icon& icon) const {
    const Vector2 position = icon.m_texture.m_position;
    const Vector2 size = icon.m_texture.m_size;

    this->render({position.x - size.x / 2.0f, position.y - size.y / 2.0f, size.x, size.y});
}

} // namespace ui