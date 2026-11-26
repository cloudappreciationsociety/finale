#include "game_state.h"

#include <iostream>

#include "asset_manager.h"
#include "combat_scene.h"
#include "menu_scene.h"

static void generate_starter_deck(std::vector<std::unique_ptr<Card>>& deck) {
    for (int32_t i = 0; i <= 5; ++i) {
        deck.push_back(std::unique_ptr<Card>(new Card("fireball")));
    }

    for (int32_t i = 0; i <= 5; ++i) {
        deck.push_back(std::unique_ptr<Card>(new Card("ice_shield")));
    }
}

GameState::GameState() : m_player(new Player) {
    this->reset();
}

void GameState::reset() {
    m_player->reset_health(60.0f);

    generate_starter_deck(m_deck);
}

void GameState::switch_scene() {
    if (m_current_scene) {
        m_current_scene->shutdown();
    }

    switch (m_next_scene_id) {
        case (SceneId::Combat): {
            CombatScene* combat_scene = new CombatScene();
            combat_scene->load_room("skeletons"); // TODO: Randomize
            combat_scene->set_deck(m_deck);
            combat_scene->m_player = m_player.get();

            m_current_scene = combat_scene;

            break;
        }
        case (SceneId::MainMenu): {
            MainMenuScene* menu = new MainMenuScene();
        }

        default:
            break;
    }

    m_current_scene->initialize();
    m_next_scene_id = SceneId::NoScene;
}

void GameState::update(float delta_time) {
    if (m_current_scene) {
        m_current_scene->update(delta_time);
    }

    if (m_next_scene_id != SceneId::NoScene) {
        this->switch_scene();
    }
}

void GameState::render() {
    if (m_current_scene) {
        m_current_scene->render();
    }
}

void GameState::render_ui() {
    if (m_current_scene) {
        m_current_scene->render_ui();
    }
}