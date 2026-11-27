#include "menu_scene.h"

#include "constants.h"

MainMenuScene::MainMenuScene() {
    m_id = SceneId::MainMenu;

    m_play_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_CENTER.y * 0.65f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_play_button.m_is_clickable = true;
    m_play_button.m_text = "Play";

    m_tutorial_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_CENTER.y * 0.75f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_tutorial_button.m_is_clickable = true;
    m_tutorial_button.m_text = "Tutorial";

    m_quit_button.set_position({constants::SCREEN_CENTER.x, constants::SCREEN_CENTER.y * 0.85f})
        .set_size({250.0f, 75.0f})
        .set_texture("ui_generic_btn");

    m_quit_button.m_is_clickable = true;
    m_quit_button.m_text = "Quit";
}

void MainMenuScene::initialize() {
    this->load_background("bg_main_menu");
}

void MainMenuScene::update(float) {
    m_play_button.update(true);
    if (IsKeyDown(KeyboardKey::KEY_ENTER)) {
        m_play_button.m_is_pressed = true;
    }

    m_tutorial_button.update(true);
    m_quit_button.update(true);
}

void MainMenuScene::render_ui() const {
    m_play_button.render();
    m_tutorial_button.render();
    m_quit_button.render();
}
