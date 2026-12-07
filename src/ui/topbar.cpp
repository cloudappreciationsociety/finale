#include "ui/topbar.h"

#include <cstdint>
#include <string>

#include "constants.h"
#include "relic.h"
#include "ui/icon.h"
#include "ui/tooltip.h"
#include "ui/ui.h"
#include "ui/widgets.h"

static constexpr float CENTER_Y = 30.0f;
static constexpr float HEIGHT = 2.0f * CENTER_Y;
static constexpr float LEFT_MARGIN = 35.0f;
static constexpr Vector2 ICON_SIZE = {50.0f, 50.0f};

namespace ui {

static void draw_relics(const Player& player) {
    constexpr Vector2 RELIC_ICON_SIZE = {40.0f, 40.0f};
    constexpr float RELIC_GAP = 8.0f;
    constexpr float TOP_MARGIN = 20.0f;

    float cursor_x = LEFT_MARGIN;

    for (const auto& relic : player.m_relics) {
        Icon icon;
        icon.set_texture(relic->m_texture)
            .set_position({cursor_x + RELIC_ICON_SIZE.x * 0.5f, HEIGHT + TOP_MARGIN})
            .set_size(RELIC_ICON_SIZE);
        icon.render();

        if (ui::is_hovered(icon)) {
            ui::tooltip(
                Tooltip(relic->m_display_name, relic->m_description)
                    .set_placement(TooltipPlacement::LeftBottom),
                icon
            );
        }

        cursor_x += RELIC_ICON_SIZE.x + RELIC_GAP;
    }
}

void topbar(const Player& player) {
    static constexpr float ICON_TEXT_GAP = 10.0f;
    static constexpr float SECTION_GAP = 35.0f;

    ui::rectangle(
        {constants::SCREEN_CENTER.x, HEIGHT * 0.5f},
        {constants::SCREEN_SIZE.x, HEIGHT},
        DARKGRAY
    );

    // Health
    float cursor_x = LEFT_MARGIN;

    Icon health_icon;
    health_icon.set_texture("i_health").set_size(ICON_SIZE).set_position({cursor_x, CENTER_Y});
    health_icon.render();

    cursor_x += ICON_SIZE.x * 0.5f + ICON_TEXT_GAP;

    const Vector2 health_bounds = ui::text_outlined(
        "main",
        TextFormat(
            "%i/%i",
            static_cast<int32_t>(player.m_health),
            static_cast<int32_t>(player.m_max_health)
        ),
        {cursor_x, CENTER_Y},
        32,
        RED,
        1.5f,
        BLACK,
        ui::Anchor::CenterLeft
    );

    // Gold
    cursor_x += health_bounds.x + SECTION_GAP + ICON_SIZE.x * 0.5f;

    Icon gold_icon;
    gold_icon.set_texture("i_gold").set_size(ICON_SIZE).set_position({cursor_x, CENTER_Y});
    gold_icon.render();

    cursor_x += ICON_SIZE.x * 0.5f + ICON_TEXT_GAP;

    ui::text_outlined(
        "main",
        std::to_string(player.m_gold).c_str(),
        {cursor_x, CENTER_Y},
        32,
        WHITE,
        1.5f,
        BLACK,
        ui::Anchor::CenterLeft
    );

    draw_relics(player);
}

} // namespace ui
