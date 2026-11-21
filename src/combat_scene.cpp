#include "combat_scene.h"

#include <algorithm>

#include "asset_manager.h"
#include "cards/card.h"
#include "ui.h"

// All possible combat encounters
static const std::unordered_map<std::string, Room> rooms = []() {
    std::unordered_map<std::string, Room> t;

    t.emplace("single_skeleton", Room {"bg_cave", {{Enemy::Type::Skeleton, 50.0f, {0.75f, 0.5f}}}});
    t.emplace(
        "skeletons",
        Room {
            "bg_cave",
            {{Enemy::Type::Skeleton, 60.0f, {0.6f, 0.45f}},
             {Enemy::Type::Skeleton, 50.0f, {0.85f, 0.5f}},
             {Enemy::Type::Skeleton, 40.0f, {0.725f, 0.6f}}}
        }
    );

    return t;
}();

CombatScene::CombatScene() {
    m_id = SceneId::Combat;
}

void CombatScene::start_player_turn() {
    m_deck.draw_cards();
    m_player->on_start_of_turn();

    m_deck.set_can_play_cards(true);
}

void CombatScene::end_player_turn() {
    m_player->on_end_of_turn();

    m_deck.set_can_play_cards(false);
}

void CombatScene::start_enemy_turn() {
    for (Enemy* enemy : m_enemies) {
        enemy->on_start_of_turn();
    }
}

void CombatScene::end_enemy_turn() {
    for (Enemy* enemy : m_enemies) {
        enemy->on_end_of_turn();
    }
}

void CombatScene::set_deck(const std::vector<std::unique_ptr<Card>>& cards) {
    m_deck.set_cards(cards);
    m_starting_cards = &cards;

    // Load combat context to all cards
    for (const auto& card : cards) {
        card.get()->m_combat_context = &m_combat_context;
    }
}

void CombatScene::load_room(const std::string& room_name) {
    const Room& room = rooms.at(room_name);

    this->load_background(room.bg_texture);

    for (const auto& spawn : room.spawns) {
        Enemy* enemy = Enemy::from_type(spawn.type);
        enemy->m_position = {
            spawn.position.x * constants::SCREEN_SIZE.x,
            spawn.position.y * constants::SCREEN_SIZE.y
        };

        if (spawn.health > 0.0f) {
            enemy->reset_health(spawn.health);
        }

        m_enemies.push_back(enemy);
    }
}

Enemy* CombatScene::get_enemy_target() const {
    Vector2 mouse_position = GetMousePosition();

    for (auto enemy : m_enemies) {
        if (!enemy->is_alive()) {
            continue;
        }

        if (enemy->is_hovering(mouse_position)) {
            return enemy;
        }
    }

    return nullptr;
}

void CombatScene::initialize() {
    m_player->m_position = {constants::SCREEN_SIZE.x * 0.25f, constants::SCREEN_CENTER.y};

    // Initialize combat context
    m_combat_context.player = m_player;
    m_combat_context.enemies = &m_enemies;

    this->start_player_turn();
}

void CombatScene::update(float delta_time) {
    m_player->update(delta_time);

    m_deck.update(delta_time);

    // Select the enemy target if we've selected a card that requires a target
    if (m_deck.is_aiming()) {
        m_deck.m_aim_target = this->get_enemy_target();
    }

    for (Enemy* enemy : m_enemies) {
        enemy->update(delta_time);
    }

    if (m_is_turn_state_complete) {
        m_is_turn_state_complete = false;

        if (m_turn_state == Turn::Player) {
            this->end_player_turn();
            m_turn_state = Turn::Enemy;
            this->start_enemy_turn();
        } else {
            this->end_enemy_turn();

            // Completed 1 turn cycle, so increment the turn number
            ++m_turn_number;
            m_turn_state = Turn::Player;
            this->start_player_turn();
        }
    }
}

void CombatScene::render() const {
    Scene::render();

    m_player->render();

    for (Enemy* enemy : m_enemies) {
        enemy->render();
    }
}

void CombatScene::render_ui() const {
    // Mana indicator
    ui::Icon mana_icon("i_mana");
    mana_icon.m_texture.m_position = {
        constants::SCREEN_SIZE.x * 0.15f,
        constants::SCREEN_SIZE.y * 0.8f
    };
    mana_icon.m_texture.m_size = {125.0f, 125.0f};
    mana_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i/%i", m_player->m_mana, m_player->m_max_mana),
        mana_icon.m_texture.m_position,
        36,
        WHITE,
        1.5f,
        BLACK
    );

    // Turn button
    ui::Icon turn_button("ui_end_turn_btn");
    turn_button.m_texture.m_position = {
        constants::SCREEN_SIZE.x * 0.85f,
        constants::SCREEN_SIZE.y * 0.8f
    };
    turn_button.m_texture.m_size = {200.0f, 150.0f};
    turn_button.render();

    ui::text_outlined("main", "End turn", turn_button.m_texture.m_position, 24, WHITE, 1.5f, BLACK);

    // Highlight the aim target
    if (Actor* target = m_deck.m_aim_target) {
        DrawRectangleLinesEx(
            {target->m_position.x - target->m_size.x / 2.0f,
             target->m_position.y - target->m_size.y / 2.0f,
             target->m_size.x,
             target->m_size.y},
            4.0f,
            RED
        );
    }

    m_deck.render_ui();

    // Statuses
    m_player->render_ui();
    for (auto enemy : m_enemies) {
        enemy->render_ui();
    }

    m_deck.render_hand();

    return;
}

void CombatScene::shutdown() {
    m_player = nullptr;

    m_deck.reset();

    // Clear combat context from all cards
    if (m_starting_cards) {
        for (const auto& card : *m_starting_cards) {
            card.get()->m_combat_context = nullptr;
        }
    }

    for (auto enemy : m_enemies) {
        delete enemy;
    }
    m_enemies.clear();

    Scene::shutdown();
}