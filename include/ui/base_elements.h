#pragma once

#include <functional>
#include <string>

#include "raylib.h"
#include "texture.h"
#include "ui/icon.h"
#include "ui/ui_manager.h"

namespace ui {

// Displays a line of text
class TextLabel: public Element {
public:
    std::string m_text;
    std::string m_font = "main";
    int32_t m_font_size = 40;
    Color m_text_color = WHITE;
    Color m_outline_color = BLACK;
    float m_outline_width = 2.0f;

    Vector2 m_position = {0.0f, 0.0f};
    float m_height = 0.0f;

public:
    explicit TextLabel(const std::string& text, int32_t font_size = 32);

    void render() const override;

    Vector2 get_size() const override {
        return {0.0f, m_height};
    }

    void set_center(Vector2 center) override {
        m_position = center;
    }
};

class Button: public Element {
public:
    ui::Icon m_icon;
    std::function<void()> m_on_click;
    std::function<void()> m_on_hover;

public:
    Button(Vector2 size);
    Button(const std::string& text, Vector2 size);

    bool update(float delta_time, const Input& input) override;
    void render() const override;

    Vector2 get_size() const override {
        return m_icon.m_texture.m_size;
    }

    void set_center(Vector2 center) override {
        m_icon.set_position(center);
    }
};

enum class GridLayout {
    Horizontal, // One row: n x 1
    Vertical, // One column: 1 x n
    Grid // col x rows, filled left to right, then top to bottom
};

class Grid: public Element {
public:
    GridLayout m_layout = GridLayout::Vertical;
    uint32_t m_columns = 0;
    uint32_t m_rows = 0;

    float m_padding = 28.0f; // Between the panel's edge and the children
    float m_spacing_x = 14.0f; // Between columns
    float m_spacing_y = 14.0f; // Between rows

    TextureInstance m_background;

private:
    std::vector<std::unique_ptr<Element>> m_children;
    Vector2 m_center = {0.0f, 0.0f};
    Vector2 m_size = {0.0f, 0.0f};

private:
    void layout();
    void remove_deleted();
    uint32_t resolve_columns(size_t child_count) const;

public:
    explicit Grid(
        GridLayout layout = GridLayout::Vertical,
        uint32_t columns = 0,
        uint32_t rows = 0
    );

    template<typename T>
    T* add(T* child) {
        m_children.push_back(std::unique_ptr<Element>(child));
        this->layout();
        return child;
    }

    void clear_children() {
        m_children.clear();
        this->layout();
    }

    void set_layout(GridLayout layout, uint32_t columns = 0, uint32_t rows = 0) {
        m_layout = layout;
        m_columns = columns;
        m_rows = rows;
        this->layout();
    }

    void set_spacing(float spacing) {
        m_spacing_x = spacing;
        m_spacing_y = spacing;
        this->layout();
    }

    bool update(float delta_time, const Input& input) override;
    void render() const override;

    Vector2 get_size() const override {
        return m_size;
    }

    void set_center(Vector2 center) override {
        m_center = center;
        this->layout();
    }

    Rectangle get_bounds() const {
        return {m_center.x - m_size.x * 0.5f, m_center.y - m_size.y * 0.5f, m_size.x, m_size.y};
    }
};

} // namespace ui