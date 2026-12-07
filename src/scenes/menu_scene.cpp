#include "scenes/menu_scene.h"

#include "audio.h"
#include "constants.h"
#include "ui/ui.h"
#include "ui/widgets.h"

static ui::Icon make_menu_button(const std::string& text, float y) {
    ui::Icon button;
    button.set_texture("ui_generic_btn")
        .set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * y})
        .set_size({250.0f, 75.0f})
        .set_text(text);
    return button;
}

// ============================================================================
// Main menu
// ============================================================================

MainMenuScene::MainMenuScene() : Scene(SceneId::MainMenu) {
    m_title.set_texture("title")
        .set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.35f})
        .set_size({1100.0f, 400.0f});

    m_play_button = make_menu_button("Play", 0.65f);
    m_tutorial_button = make_menu_button("Tutorial", 0.75f);
    m_quit_button = make_menu_button("Quit", 0.85f);
}

void MainMenuScene::initialize() {
    Scene::initialize();

    this->load_background("bg_main_menu");

    Audio::get().play_music("music_main_menu");
}

void MainMenuScene::update(float) {}

void MainMenuScene::render_ui() {
    m_title.render();

    if (ui::button(m_play_button) || IsKeyPressed(KEY_ENTER)) {
        m_next_scene_id = SceneId::Map;
    }

    if (ui::button(m_tutorial_button)) {
        m_next_scene_id = SceneId::Tutorial;
    }

    if (ui::button(m_quit_button)) {
        m_should_quit = true;
    }
}

void MainMenuScene::shutdown() {
    Audio::get().stop_active_music();
    Scene::shutdown();
}

// ============================================================================
// Win
// ============================================================================

WinScene::WinScene() : Scene(SceneId::Win) {
    m_main_menu_button = make_menu_button("Main Menu", 0.75f);
    m_quit_button = make_menu_button("Quit", 0.85f);
}

void WinScene::initialize() {
    Scene::initialize();

    this->load_background("bg_victory");

    Audio::get().play_sound("victory");
}

void WinScene::update(float) {}

void WinScene::render_ui() {
    ui::text_outlined(
        "main",
        "You escaped to paradise!!!",
        constants::SCREEN_CENTER,
        48,
        YELLOW,
        1.5f,
        BLACK
    );

    if (ui::button(m_main_menu_button) || IsKeyPressed(KEY_ENTER)) {
        m_next_scene_id = SceneId::MainMenu;
    }

    if (ui::button(m_quit_button)) {
        m_should_quit = true;
    }
}

// ============================================================================
// Lose
// ============================================================================

LoseScene::LoseScene() : Scene(SceneId::Lose) {
    m_main_menu_button = make_menu_button("Main Menu", 0.75f);
    m_quit_button = make_menu_button("Quit", 0.85f);
}

void LoseScene::initialize() {
    Scene::initialize();

    this->load_background("bg_lose");

    Audio::get().play_sound("lose");
}

void LoseScene::update(float) {}

void LoseScene::render_ui() {
    ui::text_outlined(
        "main",
        "All that for NOTHING...",
        constants::SCREEN_CENTER,
        48,
        RED,
        1.5f,
        BLACK
    );

    if (ui::button(m_main_menu_button) || IsKeyPressed(KEY_ENTER)) {
        m_next_scene_id = SceneId::MainMenu;
    }

    if (ui::button(m_quit_button)) {
        m_should_quit = true;
    }
}
