#pragma once

#include <functional>
#include <string>
#include <vector>

#include "raylib.h"
#include "ui/icon.h"
#include "ui/tooltip.h"

namespace ui {

// Call around all UI drawing
void begin_frame();
void end_frame();

// Prevent anything from reacting to the mouse
void set_input_blocked(bool blocked);
bool is_input_blocked();

// Mouse queries that respect input blocking
bool is_hovered(Rectangle bounds);
bool is_hovered(const Icon& icon);
bool was_clicked(); // Left mouse button pressed this frame

// Buttons return true if clicked

// Draws icon as a button
bool button(const Icon& icon);

// Text button with generic button texture
bool button(const std::string& text, Vector2 center, Vector2 size);

// Queue drawcalls to draw after main rendering; for tooltips
void defer(const std::function<void()>& draw);

void tooltip(const Tooltip& tooltip, Rectangle target);
void tooltip(const Tooltip& tooltip, const Icon& icon);
void tooltip_list(
    const std::vector<Tooltip>& tooltips,
    Rectangle target,
    TooltipPlacement placement
);

void panel(Rectangle bounds);

void dim_screen(float alpha = 0.75f);

} // namespace ui
