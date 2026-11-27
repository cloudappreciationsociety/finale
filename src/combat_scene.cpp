#include "combat_scene.h"

#include <algorithm>

#include "asset_manager.h"
#include "cards/card.h"
#include "effects/effect_player.h"
#include "effects/overlay_effects.h"
#include "raymath.h"
#include "ui/icon.h"
#include "ui/ui.h"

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

static void draw_target_arrow(Vector2 origin, Vector2 target) {
    static constexpr float HEIGHT = 250.0f;

    Vector2 c2 = {Lerp(origin.x, target.x, 0.25f), Lerp(origin.y, target.y, 0.25f) - HEIGHT};
    Vector2 c3 = {Lerp(origin.x, target.x, 0.75f), Lerp(origin.y, target.y, 0.75f) - HEIGHT};

    Vector2 points[] = {origin, c2, c3, target};

    DrawSplineBezierCubic(points, 4, 20.0f, RED);
}

CombatScene::CombatScene() : Scene(SceneId::Combat) {
    m_mana_indicator.set_texture("i_mana")
        .set_position({constants::SCREEN_SIZE.x * 0.15f, constants::SCREEN_SIZE.y * 0.8f})
        .set_size({125.0f, 125.0f});

    m_mana_indicator.m_font_size = 36;

    m_end_turn_button.set_texture("ui_end_turn_btn")
        .set_position({constants::SCREEN_SIZE.x * 0.85f, constants::SCREEN_SIZE.y * 0.8f})
        .set_size({200.0f, 150.0f});

    m_end_turn_button.m_text = "End turn";
    m_end_turn_button.m_is_clickable = true;
}

void CombatScene::start_player_turn() {
    EffectPlayer::get().enqueue(new effects::Banner("Your Turn"));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        m_deck.draw_cards();
        m_player->on_start_of_turn();
        m_turn_state = CombatScene::Turn::Player;
    }));
}

void CombatScene::end_player_turn() {
    m_player->on_end_of_turn();

    m_deck.set_can_play_cards(false);
    m_deck.discard_hand();
}

void CombatScene::start_enemy_turn() {
    m_turn_state = CombatScene::Turn::Enemy;

    EffectPlayer::get().enqueue(new effects::Banner("Enemy turn"));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        for (Enemy* enemy : m_enemies) {
            enemy->on_start_of_turn();
        }

        for (Enemy* enemy : m_enemies) {
            if (enemy->is_alive()) {
                enemy->take_turn();
            }
        }

        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            m_is_turn_state_complete = true;
        }));
    }));
}

void CombatScene::end_enemy_turn() {
    for (Enemy* enemy : m_enemies) {
        enemy->on_end_of_turn();
    }
}

void CombatScene::change_turn_state() {
    m_is_turn_state_complete = false;

    if (m_turn_state == Turn::Player) {
        this->end_player_turn();
        this->start_enemy_turn();
    } else {
        this->end_enemy_turn();

        // Completed 1 turn cycle, so increment the turn number
        ++m_turn_number;
        this->start_player_turn();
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

CombatScene::Status CombatScene::get_status() const {
    if (!m_player->is_alive()) {
        return CombatScene::Status::Lose;
    }

    for (auto enemy : m_enemies) {
        if (enemy->is_alive()) {
            return CombatScene::Status::Ongoing;
        }
    }

    return CombatScene::Status::Win;
}

void CombatScene::initialize() {
    Scene::initialize();

    m_player->m_position = {constants::SCREEN_SIZE.x * 0.25f, constants::SCREEN_CENTER.y};

    // Initialize combat context
    m_combat_context.player = m_player;
    m_combat_context.enemies = &m_enemies;

    for (Enemy* enemy : m_enemies) {
        enemy->m_target = m_player;
    }

    EffectPlayer::get().enqueue(new effects::FadeIn(2.0f));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() { this->start_player_turn(); }));
}

void CombatScene::update(float delta_time) {
    if (!m_player->is_alive()) {
        m_next_scene_id = SceneId::Lose;
        return;
    }

    EffectPlayer::get().update(delta_time);
    bool is_blocked = EffectPlayer::get().is_blocking();
    bool is_holding_card = m_deck.is_holding_card();

    m_player->update(delta_time);

    m_deck.set_can_play_cards(m_turn_state == Turn::Player && !is_blocked);
    m_deck.update(delta_time);

    // Select the enemy target if we've selected a card that requires a target
    if (m_deck.is_aiming()) {
        m_deck.m_aim_target = this->get_enemy_target();
    }

    m_mana_indicator.m_text = TextFormat("%i/%i", m_player->m_mana, m_player->m_max_mana);

    m_end_turn_button.m_is_enabled = (m_turn_state == Turn::Player) && !is_blocked;
    m_end_turn_button.update(!is_holding_card);
    m_end_turn_button.m_text = (m_turn_state == Turn::Player) ? "End turn" : "Enemy turn";

    if (m_end_turn_button.m_was_clicked && m_turn_state == Turn::Player
        && !m_is_turn_state_complete) {
        m_is_turn_state_complete = true;
    }

    for (Enemy* enemy : m_enemies) {
        enemy->update(delta_time);
    }

    if (m_is_turn_state_complete) {
        this->change_turn_state();
    }
}

void CombatScene::render() const {
    Scene::render();

    m_player->render();

    for (Enemy* enemy : m_enemies) {
        enemy->render();
    }

    EffectPlayer::get().render(Effect::Layer::World);
}

void CombatScene::highlight_aim_target() const {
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
}

void CombatScene::render_ui() const {
    m_mana_indicator.render();
    m_end_turn_button.render();

    if (m_deck.is_aiming()) {
        Vector2 mouse_position = GetMousePosition();
        draw_target_arrow(
            {m_deck.m_selected_card->m_model.m_position.x,
             m_deck.m_selected_card->m_model.m_position.y
                 - m_deck.m_selected_card->m_model.m_size.y * 0.5f},
            mouse_position
        );
    }

    this->highlight_aim_target();

    m_deck.render_ui();

    // Statuses
    m_player->render_ui();
    for (auto enemy : m_enemies) {
        enemy->render_ui();
    }

    m_deck.render_hand();

    EffectPlayer::get().render(Effect::Layer::Overlay);
}

void CombatScene::shutdown() {
    EffectPlayer::get().clear();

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