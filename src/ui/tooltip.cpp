#include "ui/tooltip.h"

#include <algorithm>

#include "asset_manager.h"
#include "constants.h"
#include "ui/icon.h"
#include "ui/ui.h"

namespace ui {

void draw_text_layout(
    const std::string& font,
    const TextLayout& text,
    Vector2 top_left,
    float line_spacing,
    Color color
) {
    const float line_height = text.font_size * line_spacing;

    for (size_t i = 0; i < text.lines.size(); ++i) {
        ui::text_outlined(
            font,
            text.lines[i].c_str(),
            {top_left.x, top_left.y + static_cast<float>(i) * line_height},
            text.font_size,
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

Vector2 Tooltip::measure() const {
    static constexpr float INF_HEIGHT = 123456.0f;

    m_header_layout = ui::fit_text(
        m_font,
        m_header,
        {m_max_width, INF_HEIGHT},
        m_header_font_size,
        m_header_font_size,
        m_line_spacing
    );

    m_description_layout = ui::fit_text(
        m_font,
        m_description,
        {m_max_width, INF_HEIGHT},
        m_description_font_size,
        m_description_font_size,
        m_line_spacing
    );

    return {
        std::max(m_header_layout.width, m_description_layout.width) + PADDING_X * 2.0f,
        m_header_layout.height + SECTION_GAP + m_description_layout.height + PADDING_Y * 2.0f
    };
}

void Tooltip::render(const Rectangle& target) const {
    Vector2 panel_size = this->measure();

    Rectangle panel = {0.0f, 0.0f, panel_size.x, panel_size.y};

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

    m_background.m_position = {panel.x + panel.width * 0.5f, panel.y + panel.height * 0.5f};
    m_background.m_size = {panel.width, panel.height};
    m_background.render();

    Vector2 cursor = {panel.x + PADDING_X, panel.y + PADDING_Y};
    draw_text_layout(m_font, m_header_layout, cursor, m_line_spacing, m_header_color);
    cursor.y += m_header_layout.height + SECTION_GAP;
    draw_text_layout(m_font, m_description_layout, cursor, m_line_spacing, m_description_color);
}

void Tooltip::render(const Icon& icon) const {
    const Vector2 position = icon.m_texture.m_position;
    const Vector2 size = icon.m_texture.m_size;

    this->render({position.x - size.x / 2.0f, position.y - size.y / 2.0f, size.x, size.y});
}

void render_tooltip_list(
    const std::vector<Tooltip>& tooltips,
    const Rectangle& target,
    TooltipPlacement placement,
    float spacing
) {
    std::vector<float> heights;
    float total_height = 0.0f;

    for (const Tooltip& tooltip : tooltips) {
        const float height = tooltip.measure().y;
        heights.push_back(height);

        total_height += height + spacing;
    }

    if (total_height <= 0.0f) {
        return;
    }

    float y = target.y;

    for (size_t i = 0; i < tooltips.size(); ++i) {
        Tooltip tooltip = tooltips[i];
        tooltip.set_placement(placement);

        tooltip.render({target.x, y, target.width, 0.0f});

        y += heights[i] + spacing;
    }
}

} // namespace ui