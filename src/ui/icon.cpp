#include "ui/icon.h"

#include <cmath>

#include "asset_manager.h"
#include "ui/ui.h"

static constexpr float DISABLED_ALPHA = 0.5f; // A disabled icon is drawn this opaque
static constexpr float PRESSED_BRIGHTNESS = 0.75f; // A pressed icon is drawn this bright

static Color darken_color(Color color, float factor) {
    return {
        static_cast<unsigned char>(color.r * factor),
        static_cast<unsigned char>(color.g * factor),
        static_cast<unsigned char>(color.b * factor),
        color.a
    };
}

static Color scale_alpha(Color color, float alpha_multiplier) {
    color.a = static_cast<unsigned char>(color.a * alpha_multiplier);
    return color;
}

namespace ui {

Icon& Icon::set_texture(const std::string& texture_name) {
    m_texture.load_asset(AssetManager::get().get_texture(texture_name));
    return *this;
}

Icon& Icon::set_position(Vector2 center) {
    m_texture.m_position = center;
    return *this;
}

Icon& Icon::set_size(Vector2 size) {
    m_texture.m_size = size;
    return *this;
}

Icon& Icon::set_text(const std::string& text) {
    m_text = text;
    return *this;
}

bool Icon::contains_point(Vector2 point) const {
    return std::fabs(point.x - m_texture.m_position.x) <= m_texture.m_size.x / 2.0f
        && std::fabs(point.y - m_texture.m_position.y) <= m_texture.m_size.y / 2.0f;
}

void Icon::update(bool accepts_input) {
    m_was_clicked = false;

    m_is_hovered = m_is_enabled && this->contains_point(GetMousePosition());

    if (!m_is_clickable || !m_is_enabled || !accepts_input) {
        m_is_pressed = false;
        return;
    }

    if (m_is_hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        m_is_pressed = true;
    }

    // A click is a press and a release that both happen on the icon
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (m_is_pressed && m_is_hovered) {
            m_was_clicked = true;
        }

        m_is_pressed = false;
    }
}

void Icon::render() const {
    const bool reacts = m_is_clickable && m_is_enabled;
    const bool hovered = reacts && m_is_hovered;
    const bool pressed = reacts && m_is_pressed;

    if (m_texture.is_loaded()) {
        if (hovered || pressed || !m_is_enabled) {
            // Draw a copy so the original settings stay as configured
            TextureInstance texture = m_texture;

            if (!m_is_enabled) {
                texture.m_tint = scale_alpha(texture.m_tint, DISABLED_ALPHA);
            } else if (pressed) {
                texture.m_tint = darken_color(texture.m_tint, PRESSED_BRIGHTNESS);
            }

            if (hovered) {
                texture.m_size = {
                    m_texture.m_size.x * m_hover_scale,
                    m_texture.m_size.y * m_hover_scale
                };
            }

            texture.render();
        } else {
            m_texture.render();
        }
    }

    if (!m_text.empty()) {
        const Vector2 position = {
            m_texture.m_position.x + m_text_offset.x * m_texture.m_size.x,
            m_texture.m_position.y + m_text_offset.y * m_texture.m_size.y
        };

        const Color text_color =
            m_is_enabled ? m_text_color : scale_alpha(m_text_color, DISABLED_ALPHA);
        const Color outline_color =
            m_is_enabled ? m_outline_color : scale_alpha(m_outline_color, DISABLED_ALPHA);

        if (m_outline_width > 0.0f) {
            ui::text_outlined(
                m_font,
                m_text.c_str(),
                position,
                m_font_size,
                text_color,
                m_outline_width,
                outline_color,
                Anchor::Center
            );
        } else {
            ui::text(m_font, m_text.c_str(), position, m_font_size, text_color, Anchor::Center);
        }
    }
}

} // namespace ui