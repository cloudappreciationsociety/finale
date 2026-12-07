#include "ui/widgets.h"

#include "asset_manager.h"
#include "constants.h"
#include "texture.h"

namespace ui {

static bool s_is_holding = false;
static Rectangle s_held_bounds = {0.0f, 0.0f, 0.0f, 0.0f};

static bool s_is_input_blocked = false;
static std::vector<std::function<void()>> s_deferred;

static bool same_bounds(Rectangle a, Rectangle b) {
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

void begin_frame() {
    s_is_input_blocked = false;
    s_deferred.clear();
}

void end_frame() {
    for (size_t i = 0; i < s_deferred.size(); ++i) {
        s_deferred[i]();
    }
    s_deferred.clear();

    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        s_is_holding = false;
    }
}

void set_input_blocked(bool blocked) {
    s_is_input_blocked = blocked;
}

bool is_input_blocked() {
    return s_is_input_blocked;
}

bool is_hovered(Rectangle bounds) {
    return !s_is_input_blocked && CheckCollisionPointRec(GetMousePosition(), bounds);
}

bool is_hovered(const Icon& icon) {
    return is_hovered(icon.get_bounds());
}

bool was_clicked() {
    return !s_is_input_blocked && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool button(const Icon& icon) {
    const Rectangle bounds = icon.get_bounds();
    const bool hovered = icon.m_is_enabled && is_hovered(bounds);

    if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        s_is_holding = true;
        s_held_bounds = bounds;
    }

    const bool is_held = s_is_holding && same_bounds(s_held_bounds, bounds);
    const bool clicked = is_held && hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    icon.render(hovered, is_held && hovered);

    return clicked;
}

bool button(const std::string& text, Vector2 center, Vector2 size) {
    Icon icon;
    icon.set_texture("ui_generic_btn").set_position(center).set_size(size).set_text(text);
    icon.m_hover_scale = 1.05f;

    return button(icon);
}

void defer(const std::function<void()>& draw) {
    s_deferred.push_back(draw);
}

void tooltip(const Tooltip& tooltip, Rectangle target) {
    defer([tooltip, target]() { tooltip.render(target); });
}

void tooltip(const Tooltip& tooltip, const Icon& icon) {
    ui::tooltip(tooltip, icon.get_bounds());
}

void tooltip_list(
    const std::vector<Tooltip>& tooltips,
    Rectangle target,
    TooltipPlacement placement
) {
    defer([tooltips, target, placement]() { render_tooltip_list(tooltips, target, placement); });
}

void panel(Rectangle bounds) {
    TextureInstance background(AssetManager::get().get_texture("ui_generic_bg"));
    background.m_position = {bounds.x + bounds.width * 0.5f, bounds.y + bounds.height * 0.5f};
    background.m_size = {bounds.width, bounds.height};
    background.render();
}

void dim_screen(float alpha) {
    DrawRectangle(
        0,
        0,
        static_cast<int32_t>(constants::SCREEN_SIZE.x),
        static_cast<int32_t>(constants::SCREEN_SIZE.y),
        Fade(BLACK, alpha)
    );
}

} // namespace ui
