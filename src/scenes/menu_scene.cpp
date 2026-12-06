#include "scenes/menu_scene.h"

#include "audio.h"
#include "constants.h"
#include "ui/ui.h"

MainMenuScene::MainMenuScene() : Scene(SceneId::MainMenu) {
    m_title.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.35f})
        .set_size({1100.0f, 400.0f})
        .set_texture("title");

    m_play_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.65f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_play_button.m_is_clickable = true;
    m_play_button.m_text = "Play";

    m_tutorial_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.75f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_tutorial_button.m_is_clickable = true;
    m_tutorial_button.m_text = "Tutorial";

    m_quit_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.85f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_quit_button.m_is_clickable = true;
    m_quit_button.m_text = "Quit";
}

void MainMenuScene::initialize() {
    Scene::initialize();

    this->load_background("bg_main_menu");

    Audio::get().play_music("music_main_menu");
}

void MainMenuScene::update(float) {
    m_play_button.update(true);
    if (IsKeyDown(KeyboardKey::KEY_ENTER)) {
        m_play_button.m_is_pressed = true;
    }

    m_tutorial_button.update(true);
    m_quit_button.update(true);

    if (m_quit_button.m_is_pressed) {
        m_should_quit = true;
    }

    if (m_play_button.m_is_pressed) {
        m_next_scene_id = SceneId::Map;
    }
}

void MainMenuScene::render_ui() const {
    m_title.render();
    m_play_button.render();
    m_tutorial_button.render();
    m_quit_button.render();
}

void MainMenuScene::shutdown() {
    m_play_button.reset_state();
    m_tutorial_button.reset_state();
    m_quit_button.reset_state();

    Audio::get().stop_active_music();
    Scene::shutdown();
}

WinScene::WinScene() : Scene(SceneId::Win) {
    m_main_menu_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.75f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_main_menu_button.m_is_clickable = true;
    m_main_menu_button.m_text = "Main Menu";

    m_quit_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.85f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_quit_button.m_is_clickable = true;
    m_quit_button.m_text = "Quit";
}

void WinScene::initialize() {
    Scene::initialize();

    this->load_background("bg_victory");

    Audio::get().play_sound("victory");
}

void WinScene::update(float) {
    m_main_menu_button.update(true);
    if (IsKeyDown(KeyboardKey::KEY_ENTER)) {
        m_main_menu_button.m_is_pressed = true;
    }

    m_quit_button.update(true);

    if (m_quit_button.m_is_pressed) {
        m_should_quit = true;
    }

    if (m_main_menu_button.m_is_pressed) {
        m_next_scene_id = SceneId::MainMenu;
    }
}

void WinScene::render_ui() const {
    ui::text_outlined(
        "main",
        "You escaped to paradise!!!",
        constants::SCREEN_CENTER,
        48,
        YELLOW,
        1.5f,
        BLACK
    );

    m_main_menu_button.render();
    m_quit_button.render();
}

void WinScene::shutdown() {
    m_main_menu_button.reset_state();
    m_quit_button.reset_state();

    Scene::shutdown();
}

LoseScene::LoseScene() : Scene(SceneId::Lose) {
    m_main_menu_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.75f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_main_menu_button.m_is_clickable = true;
    m_main_menu_button.m_text = "Main Menu";

    m_quit_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.85f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_quit_button.m_is_clickable = true;
    m_quit_button.m_text = "Quit";
}

void LoseScene::initialize() {
    Scene::initialize();

    this->load_background("bg_lose");

    Audio::get().play_sound("lose");
}

void LoseScene::update(float) {
    m_main_menu_button.update(true);
    if (IsKeyDown(KeyboardKey::KEY_ENTER)) {
        m_main_menu_button.m_is_pressed = true;
    }

    m_quit_button.update(true);

    if (m_quit_button.m_is_pressed) {
        m_should_quit = true;
    }

    if (m_main_menu_button.m_is_pressed) {
        m_next_scene_id = SceneId::MainMenu;
    }
}

void LoseScene::render_ui() const {
    ui::text_outlined(
        "main",
        "All that for NOTHING...",
        constants::SCREEN_CENTER,
        48,
        RED,
        1.5f,
        BLACK
    );

    m_main_menu_button.render();
    m_quit_button.render();
}

void LoseScene::shutdown() {
    m_main_menu_button.reset_state();
    m_quit_button.reset_state();

    Scene::shutdown();
}