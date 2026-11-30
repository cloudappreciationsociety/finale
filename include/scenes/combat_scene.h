#pragma once

#include <memory>
#include <random>

#include "cards/card.h"
#include "cards/deck.h"
#include "common.h"
#include "enemy.h"
#include "player.h"
#include "scenes/scene.h"
#include "ui/base_elements.h"

struct EnemySpawn {
    Enemy::Type type;
    float health; // 0 means use default
    Vector2 position; // Fractions of screen size: (0, 0) top-left, (1, 1) bottom-right
    size_t starting_action; // Index of the first action this performs
};

enum class RoomType { Normal, Elite, Boss };

struct Room {
    std::string bg_texture;
    std::vector<EnemySpawn> spawns;
};

// Passed to cards

class CombatScene: public Scene {
public:
    enum class Turn { Player, Enemy };
    enum class Status { Win, Lose, Ongoing };

    static std::string get_random_room(RoomType type);

private:
    ui::Icon m_mana_indicator;
    ui::Button* m_end_turn_button = nullptr;

    bool m_is_combat_over = false; // True when the result has been decided
    bool m_is_combat_finished = false; // True when all combat over effects have finished
    bool m_is_outcome_handled = false;
    Status m_result = Status::Ongoing;

public:
    Player* m_player = nullptr;

    std::vector<std::unique_ptr<Card>>* m_starting_cards = nullptr;
    Deck m_deck;

    uint32_t m_turn_number = 0;
    Turn m_turn_state = Turn::Player;
    bool m_is_turn_state_complete = false;

    std::vector<Enemy*> m_enemies;

    CombatContext m_combat_context;
    RoomType m_room_type = RoomType::Normal;

private:
    void start_player_turn();
    void end_player_turn();
    void start_enemy_turn();
    void end_enemy_turn();

    void change_turn_state();
    void highlight_aim_target() const;

    void update_outcome(bool is_blocked);
    void open_rewards();

public:
    CombatScene();

    void set_deck(std::vector<std::unique_ptr<Card>>& cards);
    void load_room(RoomType type, const std::string& room_name);
    Enemy* get_enemy_target() const;

    Status get_status() const;

    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() const override;
    void shutdown() override;
};