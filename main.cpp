/**
* Author: Alan Chen
* Assignment: [Your game's name here]
* Date due: [Your presentation date], 2:00pm
*
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "asset_manager.h"
#include "audio.h"
#include "cards/card.h"
#include "constants.h"
#include "effects/effect_player.h"
#include "game_state.h"
#include "room.h"
#include "shader_program.h"
#include "ui/widgets.h"

enum class AppStatus { RUNNING, TERMINATED };
AppStatus g_app_status = AppStatus::RUNNING;
ShaderProgram g_shader;
Camera2D g_camera;
GameState* g_game_state = nullptr;

float g_time_accumulator = 0.0f;
float g_previous_timestamp_sec = 0.0f;

void initialize() {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(constants::SCREEN_WIDTH, constants::SCREEN_HEIGHT, "Free of That Blasted Tower");
    SetTargetFPS(constants::TARGET_FPS);
    InitAudioDevice();

    // Fonts
    AssetManager::get().load_font("main", "assets/fonts/Minecraft.ttf");

    // Textures
    if (!AssetManager::get().load_textures("assets/textures/manifest.json")) {
        std::cerr << "Failed to load textures.\n";
        std::exit(EXIT_FAILURE);
    }

    // Audio
    if (!AssetManager::get().load_audio("assets/audio/manifest.json")) {
        std::cerr << "Failed to load audio.\n";
        std::exit(EXIT_FAILURE);
    }

    Audio::get().load_sounds(AssetManager::get().m_sounds);

    // Card data
    if (!Card::load_card_defs("resources/cards.json")) {
        std::cerr << "Failed to load card definitions.\n";
        std::exit(EXIT_FAILURE);
    }

    // Enemies and rooms
    if (!Enemy::load_definitions("resources/enemies.json")) {
        std::cerr << "Failed to load enemy definitions.\n";
        std::exit(EXIT_FAILURE);
    }

    if (!Room::load_definitions("resources/rooms.json")) {
        std::cerr << "Failed to load room definitions.\n";
        std::exit(EXIT_FAILURE);
    }

    g_shader.load("shaders/vertex.glsl", "shaders/fragment.glsl");

    g_camera.offset = constants::SCREEN_CENTER;
    g_camera.rotation = 0.0f;
    g_camera.zoom = 1.0f;
    g_camera.target = constants::SCREEN_CENTER;

    g_game_state = new GameState;
}

void process_input() {
    if (IsKeyPressed(KeyboardKey::KEY_R)) {
        g_game_state->abandon_run();
    }

    if (IsKeyDown(KeyboardKey::KEY_Q) || WindowShouldClose() || g_game_state->m_should_quit) {
        g_app_status = AppStatus::TERMINATED;
    }
}

void update() {
    float now_sec = static_cast<float>(GetTime());
    float delta_time = now_sec - g_previous_timestamp_sec;
    g_previous_timestamp_sec = now_sec;

    delta_time += g_time_accumulator; // fold in any leftover from last frame

    if (delta_time < constants::FIXED_TIMESTEP) {
        g_time_accumulator = delta_time;
        return;
    }

    while (delta_time >= constants::FIXED_TIMESTEP) {
        Entity::purge();

        g_game_state->update(constants::FIXED_TIMESTEP);
        if (g_game_state->m_should_quit) {
            g_app_status = AppStatus::TERMINATED;
        }

        delta_time -= constants::FIXED_TIMESTEP;
    }

    Audio::get().update();

    g_time_accumulator = delta_time;
}

void render() {
    g_shader.set_float("hit_health_ratio", g_game_state->m_player->m_hit_health_ratio);
    g_shader.set_float("time_since_hit", g_game_state->m_player->m_time_since_hit);
    g_shader.set_vector2("resolution", constants::SCREEN_SIZE);

    BeginDrawing();
    BeginMode2D(g_camera);

    g_shader.begin();
    g_game_state->render();
    EffectPlayer::get().render(Effect::Layer::World);
    g_shader.end();

    EndMode2D();

    ui::begin_frame();
    g_game_state->render_ui();
    ui::end_frame();

    EffectPlayer::get().render(Effect::Layer::Overlay);

    EndDrawing();
}

void shutdown() {
    Audio::get().shutdown();
    AssetManager::get().shutdown();

    g_shader.unload();

    CloseAudioDevice();
    CloseWindow();
}

int main() {
    initialize();

    while (g_app_status == AppStatus::RUNNING) {
        process_input();
        update();
        render();
    }

    shutdown();

    return 0;
}
