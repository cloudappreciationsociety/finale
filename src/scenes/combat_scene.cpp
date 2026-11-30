#include "scenes/combat_scene.h"

#include <algorithm>

#include "asset_manager.h"
#include "audio.h"
#include "cards/card.h"
#include "effects/effect_player.h"
#include "effects/overlay_effects.h"
#include "raymath.h"
#include "ui/icon.h"
#include "ui/rewards.h"
#include "ui/tooltip.h"
#include "ui/ui.h"
#include "ui/ui_manager.h"

// All possible combat encounters
static const std::unordered_map<std::string, Room> normal_rooms = []() {
    std::unordered_map<std::string, Room> t;

    t.emplace(
        "angry_skeleton",
        Room {"bg_cave", {{Enemy::Type::AngrySkeleton, 47.0f, {0.75f, 0.5f}, 0}}}
    );
    t.emplace(
        "skeletons",
        Room {
            "bg_cave",
            {{Enemy::Type::Skeleton, 13.0f, {0.6f, 0.45f}, 0},
             {Enemy::Type::Skeleton, 14.0f, {0.85f, 0.5f}, 1},
             {Enemy::Type::Skeleton, 17.0f, {0.725f, 0.6f}, 1}}
        }
    );
    t.emplace(
        "skeleton_bombs",
        Room {
            "bg_cave",
            {{Enemy::Type::Skeleton, 15.0f, {0.6f, 0.45f}, 0},
             {Enemy::Type::Bomb, 16.0f, {0.85f, 0.5f}, 0},
             {Enemy::Type::Bomb, 15.0f, {0.725f, 0.6f}, 0}}
        }
    );
    t.emplace(
        "mushrooms",
        Room {
            "bg_cave",
            {{Enemy::Type::Mushroom, 20.0f, {0.6f, 0.45f}, 0},
             {Enemy::Type::Mushroom, 23.0f, {0.85f, 0.5f}, 1}}
        }
    );

    return t;
}();

static const std::unordered_map<std::string, Room> elite_rooms = []() {
    std::unordered_map<std::string, Room> t;

    t.emplace(
        "giant_skeleton",
        Room {"bg_cave", {{Enemy::Type::GiantSkeleton, 87.0f, {0.75f, 0.5f}, 0}}}
    );

    return t;
}();

static const std::unordered_map<std::string, Room> boss_rooms = []() {
    std::unordered_map<std::string, Room> t;

    t.emplace(
        "boss_skeleton",
        Room {"bg_cave", {{Enemy::Type::BossSkeleton, 150.0f, {0.75f, 0.5f}, 0}}}
    );

    return t;
}();

static const std::unordered_map<std::string, Room>* get_room_map(RoomType type) {
    switch (type) {
        case (RoomType::Normal): {
            return &normal_rooms;
        }
        case (RoomType::Elite): {
            return &elite_rooms;
        }
        case (RoomType::Boss): {
            return &boss_rooms;
        }
        default:
            return nullptr;
    }
}

static void draw_target_arrow(Vector2 origin, Vector2 target) {
    static constexpr float HEIGHT = 250.0f;

    Vector2 c2 = {Lerp(origin.x, target.x, 0.25f), Lerp(origin.y, target.y, 0.25f) - HEIGHT};
    Vector2 c3 = {Lerp(origin.x, target.x, 0.75f), Lerp(origin.y, target.y, 0.75f) - HEIGHT};

    Vector2 points[] = {origin, c2, c3, target};

    DrawSplineBezierCubic(points, 4, 20.0f, RED);
}

std::string CombatScene::get_random_room(RoomType type) {
    const std::unordered_map<std::string, Room>* room_map = get_room_map(type);

    std::vector<std::string> room_ids;
    for (const auto& entry : *room_map) {
        room_ids.push_back(entry.first);
    }

    std::mt19937 gen((std::random_device {}()));
    std::uniform_int_distribution<std::size_t> dist(0, room_ids.size() - 1);

    return room_ids[dist(gen)];
}

CombatScene::CombatScene() : Scene(SceneId::Combat) {
    m_mana_indicator.set_texture("i_mana")
        .set_position({constants::SCREEN_SIZE.x * 0.15f, constants::SCREEN_SIZE.y * 0.8f})
        .set_size({125.0f, 125.0f});

    m_mana_indicator.m_font_size = 36;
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

    EffectPlayer::get().enqueue(new effects::Banner("Enemy Turn"));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        for (Enemy* enemy : m_enemies) {
            enemy->on_start_of_turn();
        }

        for (Enemy* enemy : m_enemies) {
            if (enemy->is_alive() && m_player->is_alive()) {
                enemy->take_turn();
            }
        }

        EffectPlayer::get().enqueue(new WaitEffect(0.5f));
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

        // If we were to die on our turn or the last enemy on their turn, we'd erroneously start
        // the next turn, so we have to wrap this.
        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            if (!m_is_combat_over) {
                this->start_enemy_turn();
            }
        }));

    } else {
        this->end_enemy_turn();

        // Completed 1 turn cycle, so increment the turn number
        ++m_turn_number;

        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            if (!m_is_combat_over) {
                this->start_player_turn();
            }
        }));
    }
}

void CombatScene::update_outcome(bool is_blocked) {
    if (!m_is_combat_over) {
        const Status status = this->get_status();
        if (status == Status::Ongoing) {
            return;
        }

        m_is_combat_over = true;
        m_result = status;
        m_deck.discard_hand();

        EffectPlayer::get().enqueue(new WaitEffect(1.0f));
        EffectPlayer::get().enqueue(new CallbackEffect([this]() { m_is_combat_finished = true; }));
        return;
    }

    if (!m_is_combat_finished || is_blocked || m_is_outcome_handled) {
        return;
    }

    m_is_outcome_handled = true;

    if (m_result == Status::Lose) {
        m_next_scene_id = SceneId::Lose;
    } else if (m_result == Status::Win && m_room_type == RoomType::Boss) {
        m_next_scene_id = SceneId::Win;
    } else {
        this->open_rewards();
    }
}

void CombatScene::open_rewards() {
    ui::RewardsConfig config;

    config.gold = 25.0f;
    if (m_room_type == RoomType::Elite) {
        config.gold *= 4;
        config.relic_count = 1;
    }

    config.player = m_player;

    config.on_gold = [this](uint32_t gold) {
        Audio::get().play_sound("gain_gold");
        m_player->m_gold += gold;
    };
    config.on_card_chosen = [this](const std::string& card_id) {
        m_starting_cards->push_back(std::unique_ptr<Card>(new Card(card_id)));
    };
    config.on_relic = [this](const std::string& relic_id) {
        m_player->add_relic(Relic::create(relic_id));
    };
    config.on_proceed = [this]() { m_next_scene_id = SceneId::Map; };

    ui::open_rewards_screen(config);
}

void CombatScene::set_deck(std::vector<std::unique_ptr<Card>>& cards) {
    m_deck.set_cards(cards);
    m_starting_cards = &cards;

    // Load combat context to all cards
    for (const auto& card : cards) {
        card.get()->m_combat_context = &m_combat_context;
    }
}

void CombatScene::load_room(RoomType type, const std::string& room_name) {
    m_room_type = type;

    const Room& room = get_room_map(type)->at(room_name);

    this->load_background(room.bg_texture);

    for (const auto& spawn : room.spawns) {
        Enemy* enemy = Enemy::from_type(spawn.type);
        enemy->m_position = {
            spawn.position.x * constants::SCREEN_SIZE.x,
            spawn.position.y * constants::SCREEN_SIZE.y
        };

        if (spawn.starting_action > 0) {
            enemy->m_cycle_index = spawn.starting_action;
        }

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
    m_combat_context.deck = &m_deck;

    m_player->m_combat_context = &m_combat_context;
    for (Enemy* enemy : m_enemies) {
        enemy->m_target = m_player;
        enemy->m_combat_context = &m_combat_context;
    }

    m_is_combat_over = false;
    m_is_combat_finished = false;
    m_is_outcome_handled = false;
    m_result = Status::Ongoing;

    m_end_turn_button =
        ui::Manager::get().add(ui::LayerId::Hud, new ui::Button("End turn", {200.0f, 150.0f}));
    m_end_turn_button->m_icon.set_texture("ui_end_turn_btn");
    m_end_turn_button->set_center(
        {constants::SCREEN_SIZE.x * 0.85f, constants::SCREEN_SIZE.y * 0.8f}
    );
    m_end_turn_button->m_on_click = [this]() {
        if (m_turn_state == Turn::Player && !m_is_turn_state_complete) {
            m_is_turn_state_complete = true;
        }
    };

    EffectPlayer::get().enqueue(new effects::FadeIn(2.0f));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        this->start_player_turn();

        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            for (auto& relic : m_player->m_relics) {
                relic->on_combat_start(m_combat_context);
            }
        }));
    }));
}

void CombatScene::update(float delta_time) {
    EffectPlayer::get().update(delta_time);
    const bool is_blocked = EffectPlayer::get().is_blocking();
    const bool is_ui_blocked = ui::Manager::get().is_input_blocked(ui::LayerId::Hud);
    const bool can_act = (m_turn_state == Turn::Player) && !is_blocked && !m_is_combat_over;

    this->update_outcome(is_blocked);

    m_player->update(delta_time);

    m_deck.set_can_play_cards(can_act && !is_ui_blocked);
    m_deck.update(delta_time);

    // Select the enemy target if we've selected a card that requires a target
    if (m_deck.is_aiming()) {
        m_deck.m_aim_target = this->get_enemy_target();
    }

    m_mana_indicator.update(true);
    m_mana_indicator.m_text = TextFormat("%i/%i", m_player->m_mana, m_player->m_max_mana);

    m_end_turn_button->m_icon.m_is_enabled = can_act && !m_deck.is_holding_card();
    m_end_turn_button->m_icon.set_text((m_turn_state == Turn::Player) ? "End turn" : "Enemy turn");

    for (Enemy* enemy : m_enemies) {
        enemy->update(delta_time);
    }

    if (m_is_turn_state_complete && !m_is_combat_over) {
        this->change_turn_state();
    }
}

void CombatScene::render() const {
    Scene::render();

    m_player->render();

    for (Enemy* enemy : m_enemies) {
        enemy->render();
    }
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
    if (m_mana_indicator.m_is_hovered) {
        ui::Tooltip("Mana", "Spend to play cards.\nRefills at the start of your turn.")
            .set_placement(ui::TooltipPlacement::RightTop)
            .render(m_mana_indicator);
    }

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

    // Health bars, status effects
    m_player->render_ui();
    for (auto enemy : m_enemies) {
        enemy->render_ui();
    }

    m_deck.render_hand();
    m_deck.render_ui();

    // Tooltips on actors
    const bool should_render_tooltips =
        !ui::Manager::get().is_input_blocked(ui::LayerId::Hud) && !m_deck.is_holding_card();
    if (should_render_tooltips) {
        m_player->render_tooltips();
        for (auto enemy : m_enemies) {
            enemy->render_tooltips();
        }
    }
}

void CombatScene::shutdown() {
    EffectPlayer::get().clear();

    ui::Manager::get().clear();
    m_end_turn_button = nullptr;

    m_player->clear_status_effects();
    m_player->m_combat_context = nullptr;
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