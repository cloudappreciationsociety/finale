#include "combat_scene.h"

#include "asset_manager.h"
#include "card.h"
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

void CombatScene::draw_cards() {}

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

void CombatScene::initialize() {
    m_player->m_position = {constants::SCREEN_SIZE.x * 0.25f, constants::SCREEN_CENTER.y};

    for (Card* c : *m_deck) {
        m_hand.push_back(c);
        c->set_pose({constants::SCREEN_CENTER.x, 0.6 * constants::SCREEN_HEIGHT}, 0.0f, 1.0f);
    }
}

void CombatScene::update(float delta_time) {
    m_player->update(delta_time);

    for (Card* card : *m_deck) {
        card->update(delta_time);
    }

    for (Enemy* enemy : m_enemies) {
        enemy->update(delta_time);
    }

    if (m_is_turn_state_complete) {
        m_is_turn_state_complete = false;

        // Completed 1 turn cycle, so increment the turn number
        if (m_turn_state == Turn::Enemy) {
            ++m_turn_number;
        }

        m_turn_state = (m_turn_state == Turn::Player) ? Turn::Enemy : Turn::Player;
    }
}

void CombatScene::render() const {
    Scene::render();

    m_player->render();

    for (Card* card : m_hand) {
        card->render();
    }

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
    mana_icon.m_texture.m_size = {100.0f, 100.0f};
    mana_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i/%i", m_player->m_mana, m_player->m_max_mana),
        mana_icon.m_texture.m_position,
        24,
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

    // Statuses
    m_player->render_ui();

    for (auto enemy : m_enemies) {
        enemy->render_ui();
    }

    return;
}

void CombatScene::shutdown() {
    m_player = nullptr;

    for (auto enemy : m_enemies) {
        delete enemy;
    }
    m_enemies.clear();

    Scene::shutdown();
}