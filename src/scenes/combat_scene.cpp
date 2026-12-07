#include "scenes/combat_scene.h"

#include <algorithm>

#include "asset_manager.h"
#include "audio.h"
#include "cards/card.h"
#include "effects/effect_player.h"
#include "effects/overlay_effects.h"
#include "raymath.h"
#include "ui/icon.h"
#include "ui/tooltip.h"
#include "ui/topbar.h"
#include "ui/ui.h"
#include "ui/widgets.h"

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
    m_end_turn_button.m_hover_scale = 1.05f;
}

// Whether the player can play cards and end the turn right now
bool CombatScene::can_act() const {
    return m_turn_state == Turn::Player && !EffectPlayer::get().is_blocking() && !m_is_combat_over;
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

    config.gold = 25;
    config.relic_count = 1;

    if (m_room_type == RoomType::Elite) {
        config.gold *= 4;
    }

    config.player = m_player;
    config.deck = m_starting_cards;

    m_rewards.open(config);
}

void CombatScene::set_deck(std::vector<std::unique_ptr<Card>>& cards) {
    m_deck.set_cards(cards);
    m_starting_cards = &cards;

    // Load combat context to all cards
    for (const auto& card : cards) {
        card.get()->m_combat_context = &m_combat_context;
    }
}

bool CombatScene::load_room(const std::string& room_id) {
    const Room* room = Room::find(room_id);
    if (room == nullptr) {
        return false;
    }

    m_room_type = room->type;
    this->load_background(room->bg_texture);

    for (const EnemySpawn& spawn : room->spawns) {
        Enemy* enemy = Enemy::create(spawn.enemy_id);
        if (enemy == nullptr) {
            continue;
        }

        enemy->m_position = {
            spawn.position.x * constants::SCREEN_SIZE.x,
            spawn.position.y * constants::SCREEN_SIZE.y
        };

        enemy->m_cycle_index = spawn.starting_action;

        if (spawn.health > 0.0f) {
            enemy->reset_health(spawn.health);
        }

        m_enemies.push_back(enemy);
    }

    Audio::get().play_music(room->bg_music);

    return true;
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

    m_turn_state = Turn::Player;
    m_is_turn_state_complete = false;
    m_turn_number = 0;

    m_is_combat_over = false;
    m_is_combat_finished = false;
    m_is_outcome_handled = false;
    m_result = Status::Ongoing;

    EffectPlayer::get().enqueue(new effects::FadeIn(2.0f));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        this->start_player_turn();

        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            for (auto& relic : m_player->m_relics) {
                relic->on_combat_start(m_combat_context);
            }
        }));

        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            for (auto& enemy : m_enemies) {
                enemy->on_combat_start();
            }
        }));
    }));
}

void CombatScene::update(float delta_time) {
    EffectPlayer::get().update(delta_time);
    this->update_outcome(EffectPlayer::get().is_blocking());

    m_player->update(delta_time);

    m_deck.set_can_play_cards(this->can_act());
    m_deck.update(delta_time);

    // Select the enemy target if we've selected a card that requires a target
    if (m_deck.is_aiming()) {
        m_deck.m_aim_target = this->get_enemy_target();
    }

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

void CombatScene::render_ui() {
    // Nothing under the rewards screen reacts while it's up
    ui::set_input_blocked(m_rewards.is_open());

    // Mana
    ui::Icon mana = m_mana_indicator;
    mana.m_text = TextFormat("%i/%i", m_player->m_mana, m_player->m_max_mana);
    mana.render();

    if (ui::is_hovered(mana)) {
        ui::tooltip(
            ui::Tooltip("Mana", "Spend to play cards.\nRefills at the start of your turn.")
                .set_placement(ui::TooltipPlacement::RightTop),
            mana
        );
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

    // End turn
    ui::Icon end_turn = m_end_turn_button;
    end_turn.m_text = (m_turn_state == Turn::Player) ? "End turn" : "Enemy turn";
    end_turn.m_is_enabled = this->can_act() && !m_deck.is_holding_card();

    if (ui::button(end_turn) && !m_is_turn_state_complete) {
        m_is_turn_state_complete = true;
    }

    // Tooltips on actors, over the rest of the UI
    if (!ui::is_input_blocked() && !m_deck.is_holding_card()) {
        ui::defer([this]() {
            m_player->render_tooltips();
            for (auto enemy : m_enemies) {
                enemy->render_tooltips();
            }
        });
    }

    ui::topbar(*m_player);

    ui::set_input_blocked(false);

    if (m_rewards.run()) {
        m_next_scene_id = SceneId::Map;
    }
}

void CombatScene::shutdown() {
    Audio::get().stop_active_music();
    EffectPlayer::get().clear();

    m_rewards.close();

    m_player->clear_status_effects();
    m_player->m_defense = 0.0f;
    m_player->m_mana = 0;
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
