#include "game_state.h"

#include <iostream>
#include <unordered_set>

#include "asset_manager.h"
#include "combat_scene.h"
#include "map_scene.h"
#include "menu_scene.h"

static void generate_starter_deck(std::vector<std::unique_ptr<Card>>& deck) {
    deck.clear();

    for (int32_t i = 0; i <= 5; ++i) {
        deck.push_back(std::unique_ptr<Card>(new Card("fireball")));
    }

    for (int32_t i = 0; i <= 5; ++i) {
        deck.push_back(std::unique_ptr<Card>(new Card("ice_shield")));
    }
}

GameState::GameState() : m_player(new Player), m_topbar(m_player.get()) {
    m_scenes.emplace(SceneId::MainMenu, std::unique_ptr<Scene>(new MainMenuScene));
    m_scenes.emplace(SceneId::Combat, std::unique_ptr<Scene>(new CombatScene));
    m_scenes.emplace(SceneId::Map, std::unique_ptr<Scene>(new MapScene));
    m_scenes.emplace(SceneId::Win, std::unique_ptr<Scene>(new WinScene));
    m_scenes.emplace(SceneId::Lose, std::unique_ptr<Scene>(new LoseScene));

    this->reset();

    // Initialize main menu
    m_current_scene = m_scenes.at(SceneId::MainMenu).get();
    m_current_scene->initialize();
}

void GameState::reset() {
    m_player->reset_health(10.0f);
    m_map.generate();

    generate_starter_deck(m_deck);
}

void GameState::switch_scene() {
    auto next_scene_id = m_current_scene->m_next_scene_id;

    if (m_current_scene) {
        // Switching from the main menu -> reset
        if (m_current_scene->m_id == SceneId::MainMenu && next_scene_id == SceneId::Map) {
            this->reset();
        }

        m_current_scene->shutdown();
    }

    switch (next_scene_id) {
        case (SceneId::Combat): {
            CombatScene* combat_scene =
                dynamic_cast<CombatScene*>(m_scenes.at(SceneId::Combat).get());
            combat_scene->load_room("skeletons"); // TODO: Randomize
            combat_scene->set_deck(m_deck);
            combat_scene->m_player = m_player.get();

            m_current_scene = combat_scene;

            break;
        }

        case (SceneId::Map): {
            MapScene* map_scene = dynamic_cast<MapScene*>(m_scenes.at(SceneId::Map).get());
            map_scene->load_map(&m_map);
            map_scene->m_player = m_player.get();

            m_current_scene = map_scene;

            break;
        }

        default: {
            m_current_scene = m_scenes.at(next_scene_id).get();
            break;
        }
    }

    m_current_scene->initialize();
}

void GameState::update(float delta_time) {
    if (m_current_scene) {
        m_current_scene->update(delta_time);
    }

    if (m_current_scene->m_next_scene_id != SceneId::NoScene) {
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

    static const std::unordered_set<SceneId> NO_TOPBAR_SCENES =
        {SceneId::MainMenu, SceneId::Win, SceneId::Lose};

    if (m_current_scene && NO_TOPBAR_SCENES.count(m_current_scene->m_id) == 0) {
        m_topbar.render();
    }
}