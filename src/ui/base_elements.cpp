#include "ui/base_elements.h"

#include <algorithm>
#include <cmath>

#include "asset_manager.h"
#include "ui/ui.h"

namespace ui {

// ============================================================================
// TextLabel
// ============================================================================

TextLabel::TextLabel(const std::string& text, int32_t font_size) :
    m_text(text),
    m_font_size(font_size),
    m_height(static_cast<float>(font_size) * 1.3f) {}

void TextLabel::render() const {
    if (m_outline_width > 0.0f) {
        ui::text_outlined(
            m_font,
            m_text.c_str(),
            m_position,
            m_font_size,
            m_text_color,
            m_outline_width,
            m_outline_color,
            Anchor::Center
        );
    } else {
        ui::text(m_font, m_text.c_str(), m_position, m_font_size, m_text_color, Anchor::Center);
    }
}

// ============================================================================
// Button
// ============================================================================

Button::Button(Vector2 size) : Button("", size) {}

Button::Button(const std::string& text, Vector2 size) {
    m_icon.set_texture("ui_generic_btn").set_text(text).set_size(size);

    m_icon.m_font_size = 24;
    m_icon.m_is_clickable = true;
    m_icon.m_hover_scale = 1.05f;
}

bool Button::update(float, const Input& input) {
    // Something above covers the mouse: no hover, no clicks
    if (input.is_blocked) {
        m_icon.reset_state();
        return false;
    }

    const bool is_over = m_icon.contains_point(input.mouse_position);

    m_icon.update(true);

    if (m_icon.m_is_hovered && m_on_hover) {
        m_on_hover();
    }

    if (m_icon.m_was_clicked && m_on_click) {
        m_on_click();
    }

    return is_over;
}

void Button::render() const {
    m_icon.render();
}

// ============================================================================
// Grid
// ============================================================================

Grid::Grid(GridLayout layout, uint32_t columns, uint32_t rows) :
    m_layout(layout),
    m_columns(columns),
    m_rows(rows) {
    m_background.load_asset(AssetManager::get().get_texture("ui_generic_bg"));
}

// How many columns the visible children are arranged in
uint32_t Grid::resolve_columns(size_t child_count) const {
    if (child_count == 0) {
        return 1;
    }

    switch (m_layout) {
        case (GridLayout::Horizontal):
            return child_count;
        case (GridLayout::Vertical):
            return 1;
        default:
            return m_columns;
    }
}

void Grid::layout() {
    // Collect visible children
    std::vector<Element*> items;
    for (const auto& child : m_children) {
        if (child->m_is_visible) {
            items.push_back(child.get());
        }
    }

    const size_t count = items.size();
    const int32_t columns = this->resolve_columns(count);

    // Hold at most columns * rows children
    if (m_layout == GridLayout::Grid) {
        const size_t capacity = static_cast<size_t>(m_columns) * static_cast<size_t>(m_rows);
        if (items.size() > capacity) {
            items.resize(capacity);
        }
    }

    const int32_t rows = (count + columns - 1) / columns; // 0 when there are no children

    // Column widths and row heights come from the largest child in each
    std::vector<float> column_widths(columns, 0.0f);
    std::vector<float> row_heights(rows, 0.0f);

    for (int32_t i = 0; i < count; ++i) {
        const Vector2 size = items[i]->get_size();
        const size_t column = static_cast<size_t>(i % columns);
        const size_t row = static_cast<size_t>(i / columns);

        column_widths[column] = std::max(column_widths[column], size.x);
        row_heights[row] = std::max(row_heights[row], size.y);
    }

    float content_width = 0.0f;
    for (float width : column_widths) {
        content_width += width;
    }
    content_width += m_spacing_x * static_cast<float>(std::max(columns - 1, 0));

    float content_height = 0.0f;
    for (float height : row_heights) {
        content_height += height;
    }
    content_height += m_spacing_y * static_cast<float>(std::max(rows - 1, 0));

    // Total size includes padding
    m_size = {content_width + m_padding * 2.0f, content_height + m_padding * 2.0f};

    if (m_background.is_loaded()) {
        m_background.m_size = m_size;
        m_background.m_position = m_center;
    }

    const float left = m_center.x - content_width * 0.5f;
    const float top = m_center.y - content_height * 0.5f;

    // Compute column and row start positions with prefix sums
    std::vector<float> column_x(static_cast<size_t>(columns), left);
    for (int32_t c = 1; c < columns; ++c) {
        column_x[c] = column_x[c - 1] + column_widths[c - 1] + m_spacing_x;
    }

    std::vector<float> row_y(row_heights.size(), top);
    for (size_t r = 1; r < row_y.size(); ++r) {
        row_y[r] = row_y[r - 1] + row_heights[r - 1] + m_spacing_y;
    }

    for (int32_t i = 0; i < count; ++i) {
        const size_t column = static_cast<size_t>(i % columns);
        const size_t row = static_cast<size_t>(i / columns);

        items[i]->set_center(
            {column_x[column] + column_widths[column] * 0.5f, row_y[row] + row_heights[row] * 0.5f}
        );
    }
}

void Grid::remove_deleted() {
    const size_t old_count = m_children.size();

    m_children.erase(
        std::remove_if(
            m_children.begin(),
            m_children.end(),
            [](const std::unique_ptr<Element>& child) { return child->is_marked_for_deletion(); }
        ),
        m_children.end()
    );

    if (m_children.size() != old_count) {
        this->layout();
    }
}

bool Grid::update(float delta_time, const Input& input) {
    this->remove_deleted();

    // Topmost child first
    bool is_over_child = false;
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
        Element* child = it->get();
        if (!child->m_is_visible) {
            continue;
        }

        if (child->update(delta_time, input)) {
            is_over_child = true;
        }
    }

    // A click can remove a child so call this again
    this->remove_deleted();

    if (input.is_blocked) {
        return false;
    }

    return is_over_child || CheckCollisionPointRec(input.mouse_position, this->get_bounds());
}

void Grid::render() const {
    if (m_background.is_loaded()) {
        m_background.render();
    }

    for (const auto& child : m_children) {
        if (child->m_is_visible) {
            child->render();
        }
    }
}

} // namespace ui