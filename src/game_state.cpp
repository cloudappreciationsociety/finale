#include "game_state.h"

#include <iostream>

#include "asset_manager.h"
#include "effects/effect_player.h"
#include "scenes/combat_scene.h"
#include "scenes/map_scene.h"
#include "scenes/menu_scene.h"
#include "scenes/merchant_scene.h"
#include "scenes/rest_scene.h"
#include "scenes/tutorial_scene.h"

static void generate_starter_deck(std::vector<std::unique_ptr<Card>>& deck) {
    deck.clear();

    for (int32_t i = 0; i <= 4; ++i) {
        deck.push_back(std::unique_ptr<Card>(new Card("fireball")));
    }

    for (int32_t i = 0; i <= 3; ++i) {
        deck.push_back(std::unique_ptr<Card>(new Card("ice_shield")));
    }

    deck.push_back(std::unique_ptr<Card>(new Card("combustion")));
}

GameState::GameState() : m_player(new Player) {
    m_scenes.emplace(SceneId::MainMenu, std::unique_ptr<Scene>(new MainMenuScene));
    m_scenes.emplace(SceneId::Combat, std::unique_ptr<Scene>(new CombatScene));
    m_scenes.emplace(SceneId::Map, std::unique_ptr<Scene>(new MapScene));
    m_scenes.emplace(SceneId::Win, std::unique_ptr<Scene>(new WinScene));
    m_scenes.emplace(SceneId::Lose, std::unique_ptr<Scene>(new LoseScene));
    m_scenes.emplace(SceneId::Rest, std::unique_ptr<Scene>(new RestScene));
    m_scenes.emplace(SceneId::Merchant, std::unique_ptr<Scene>(new MerchantScene));
    m_scenes.emplace(SceneId::Tutorial, std::unique_ptr<Scene>(new TutorialScene));

    this->reset();

    // Initialize main menu
    m_current_scene = m_scenes.at(SceneId::MainMenu).get();
    m_current_scene->initialize();
}

void GameState::reset() {
    m_player->m_gold = 99;
    m_player->reset_health(60.0f);
    m_player->clear_status_effects();
    m_player->m_relics.clear();

    m_map.reset();
    m_map.generate();
    m_current_level = 1;

    generate_starter_deck(m_deck);
}

void GameState::abandon_run() {
    if (!m_started_run) {
        return;
    }

    if (m_current_scene) {
        m_current_scene->m_next_scene_id = SceneId::Lose;
    }

    this->reset();
}

void GameState::switch_scene() {
    auto next_scene_id = this->get_next_scene_id();

    if (m_current_scene) {
        // Main menu to map -> reset, start run
        if (m_current_scene->m_id == SceneId::MainMenu && next_scene_id == SceneId::Map) {
            this->reset();
            m_started_run = true;
        }

        m_current_scene->shutdown();
    }

    m_player->reset_shader_params();

    switch (next_scene_id) {
        case (SceneId::Combat):
        case (SceneId::EliteCombat):
        case (SceneId::Boss): {
            CombatScene* combat_scene =
                dynamic_cast<CombatScene*>(m_scenes.at(SceneId::Combat).get());

            RoomType room_type = RoomType::Normal;
            if (next_scene_id == SceneId::EliteCombat) {
                room_type = RoomType::Elite;
            } else if (next_scene_id == SceneId::Boss) {
                room_type = RoomType::Boss;
            }

            const std::string room_id = Room::get_random_id(room_type);
            if (!combat_scene->load_room(room_id)) {
                std::cerr << "No room to load for this combat.\n";
            }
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

        case (SceneId::Rest): {
            RestScene* rest_scene = dynamic_cast<RestScene*>(m_scenes.at(SceneId::Rest).get());
            rest_scene->m_player = m_player.get();
            rest_scene->m_deck = &m_deck;

            m_current_scene = rest_scene;
            break;
        }

        case (SceneId::Merchant): {
            MerchantScene* merchant_scene =
                dynamic_cast<MerchantScene*>(m_scenes.at(SceneId::Merchant).get());
            merchant_scene->m_player = m_player.get();
            merchant_scene->m_deck = &m_deck;

            m_current_scene = merchant_scene;
            break;
        }

        case (SceneId::Lose):
        case (SceneId::Win): {
            m_started_run = false;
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

        if (m_current_scene->m_should_quit) {
            m_should_quit = true;
        }
    }

    SceneId next_scene_id = this->get_next_scene_id();
    if (next_scene_id != SceneId::NoScene) {
        // We passed the level
        if (next_scene_id == SceneId::Map && m_current_scene->m_id != SceneId::MainMenu) {
            m_map.advance();
        }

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
