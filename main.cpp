#include "asset_manager.h"
#include "combat_scene.h"
#include "constants.h"
#include "shader_program.h"

enum class AppStatus { RUNNING, TERMINATED };
AppStatus g_app_status = AppStatus::RUNNING;
ShaderProgram g_shader;
Camera2D g_camera = {0};

void initialize() {
    InitWindow(constants::SCREEN_WIDTH, constants::SCREEN_HEIGHT, "Final");
    SetTargetFPS(constants::TARGET_FPS);
    InitAudioDevice();

    AssetManager::get().load_textures("assets/textures/manifest.json");

    g_shader.load("shaders/vertex.glsl", "shaders/fragment.glsl");

    g_camera.offset = constants::SCREEN_CENTER;
    g_camera.rotation = 0.0f;
    g_camera.zoom = 1.0f;
}

void processInput() {
    if (IsKeyDown(KeyboardKey::KEY_Q) || WindowShouldClose()) {
        g_app_status = AppStatus::TERMINATED;
    }
}

void update() {}

void render() {
    BeginDrawing();
    BeginMode2D(g_camera);
    g_shader.begin();

    //gCurrentScene->render();

    g_shader.end();
    EndMode2D();
    EndDrawing();
}

void shutdown() {
    AssetManager::get().shutdown();

    CloseAudioDevice();
    CloseWindow();
}

int main() {
    initialize();

    while (g_app_status == AppStatus::RUNNING) {
        processInput();
        update();
        render();
    }

    shutdown();

    return 0;
}