#include "scenes/tutorial_scene.h"

#include "audio.h"
#include "constants.h"

TutorialScene::TutorialScene() : Scene(SceneId::Tutorial) {
    Page map_page;
    map_page.header = "Map";
    map_page.image.set_texture("tut_map").set_position(constants::SCREEN_CENTER);
    m_pages.push_back(std::move(map_page));

    Page combat_page;
    combat_page.header = "Combat";
    combat_page.image.set_texture("tut_combat").set_position(constants::SCREEN_CENTER);
    m_pages.push_back(std::move(combat_page));

    m_exit_button.set_texture("ui_generic_btn")
        .set_position({constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.9f})
        .set_size({250.0f, 75.0f})
        .set_text("Exit");

    m_next_page_button.set_texture("ui_arrow")
        .set_position({constants::SCREEN_WIDTH * 0.95f, constants::SCREEN_CENTER.y})
        .set_size({125.0f, 125.0f})
        .set_text("Next");
    m_next_page_button.m_texture.m_tint = GREEN;

    m_prev_page_button.set_texture("ui_arrow")
        .set_position({constants::SCREEN_WIDTH * 0.05f, constants::SCREEN_CENTER.y})
        .set_size({125.0f, 125.0f})
        .set_text("Previous");
    m_prev_page_button.m_texture.m_tint = RED;
    m_prev_page_button.m_texture.m_is_flipped_x = true;
}

void TutorialScene::initialize() {
    Scene::initialize();

    m_current_page = 0;

    this->load_background("bg_tutorial");
}

void TutorialScene::update(float delta_time) {}

void TutorialScene::render_ui() {
    const auto& page = m_pages.at(m_current_page);
    ui::text_outlined(
        "main",
        TextFormat(
            "Tutorial - %s (%i / %i)",
            page.header.c_str(),
            static_cast<int32_t>(m_current_page + 1),
            m_pages.size()
        ),
        {constants::SCREEN_CENTER.x, constants::SCREEN_HEIGHT * 0.10f},
        32,
        WHITE,
        1.5f,
        BLACK
    );

    page.image.render();

    if (ui::button(m_exit_button)) {
        m_next_scene_id = SceneId::MainMenu;
    }

    m_next_page_button.m_is_enabled = (m_current_page < m_pages.size() - 1);
    if (ui::button(m_next_page_button)) {
        ++m_current_page;
    }

    m_prev_page_button.m_is_enabled = (m_current_page > 0);
    if (ui::button(m_prev_page_button)) {
        --m_current_page;
    }
}

void TutorialScene::shutdown() {
    m_current_page = 0;

    Scene::shutdown();
}