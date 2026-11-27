#include "ui/topbar.h"

#include "constants.h"
#include "ui/icon.h"
#include "ui/ui.h"

static constexpr Vector2 ICON_SIZE = {50.0f, 50.0f};

namespace ui {

Topbar::Topbar(Player* player) : m_player(player) {
    m_health_icon.set_texture("i_health").set_size(ICON_SIZE);
    m_gold_icon.set_texture("i_gold").set_size(ICON_SIZE);
}

void Topbar::render() const {
    static constexpr float CENTER_Y = 30.0f;
    static constexpr float HEIGHT = 2.0f * CENTER_Y;
    static constexpr Vector2 ICON_SIZE = {50.0f, 50.0f};

    ui::rectangle(
        {constants::SCREEN_CENTER.x, HEIGHT * 0.5f},
        {constants::SCREEN_SIZE.x, HEIGHT},
        DARKGRAY
    );

    float cursor_x = 35.0f;

    m_health_icon.set_position({cursor_x, CENTER_Y});
    m_health_icon.render();

    cursor_x += m_health_icon.m_texture.m_size.x * 0.5f;
    cursor_x += 10.0f;

    Vector2 bounds = ui::text_outlined(
        "main",
        TextFormat(
            "%i/%i",
            static_cast<int32_t>(m_player->m_health),
            static_cast<int32_t>(m_player->m_max_health)
        ),
        {cursor_x, CENTER_Y},
        32,
        RED,
        1.5,
        BLACK,
        ui::Anchor::CenterLeft
    );

    cursor_x += bounds.x + 35.0f;
    cursor_x += ICON_SIZE.x * 0.5f;

    m_gold_icon.set_position({cursor_x, CENTER_Y});
    m_gold_icon.render();

    cursor_x += ICON_SIZE.x * 0.5f;

    ui::text_outlined(
        "main",
        std::to_string(m_player->m_gold).c_str(),
        {cursor_x, CENTER_Y},
        32,
        WHITE,
        1.5,
        BLACK,
        ui::Anchor::CenterLeft
    );
}

} // namespace ui
