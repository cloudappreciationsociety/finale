#pragma once

#include <cstdint>

#include "raylib.h"

namespace constants {

// Screen dimensions
constexpr int32_t SCREEN_WIDTH = 1600;
constexpr int32_t SCREEN_HEIGHT = 1200;

constexpr Vector2 SCREEN_CENTER = {SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f};
constexpr Vector2 SCREEN_SIZE = {
    static_cast<float>(SCREEN_WIDTH),
    static_cast<float>(SCREEN_HEIGHT)
};

constexpr int32_t TARGET_FPS = 60;
constexpr float FIXED_TIMESTEP = 1.0f / TARGET_FPS;

} // namespace constants